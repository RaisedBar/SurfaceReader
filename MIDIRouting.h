// MIDIRouting.h
// Checks a surface's MIDI ports for setups that would create a MIDI loop.
//
// SurfaceReader forwards everything from the hardware input to the hardware output (controller to DAW),
// and everything from the display input to the display output (DAW to controller).
// With a virtual port such as a loopMIDI port, whatever is sent to its output arrives at its input,
// which has the same name. So if a port SurfaceReader sends to is also one it receives from,
// its messages come straight back and are forwarded again, without end.
// The only port that may appear twice is the controller itself, as the hardware input and the display output.

#ifndef MIDI_ROUTING_H
#define MIDI_ROUTING_H

#pragma once

#include <chrono>
#include <deque>
#include <mutex>
#include <string>
#include <vector>

#include <wx/string.h>

#include "MIDI.h"


// On Windows, RtMidi adds a space and the port's current number to each name, so that
// identical devices get different names, for example "loopMIDI Port 2".
// Remove that suffix so a port can still be recognised after Windows renumbers the ports,
// and so the input and output of the same virtual port, which have different numbers, compare equal.
inline std::string BaseMIDIPortName( const std::string & strName, int nPortID)
{
#ifdef __WINDOWS__
if (nPortID >= 0)
{
std::string strSuffix = " " + std::to_string( nPortID);

if ((strName.size() > strSuffix.size())
	&& (strName.compare( strName.size() - strSuffix.size(), strSuffix.size(), strSuffix) == 0))
{
return strName.substr( 0, strName.size() - strSuffix.size());
}
}
#endif

return strName;
}


// The name to compare for one of a surface's ports.
// Empty when no port is chosen, or for a virtual port that SurfaceReader creates itself,
// which always has a name of its own and so can't clash.
inline std::string RoutePortName( const std::string & strName, int nPortID)
{
if ((nPortID < 0) || (nPortID == VP_PORT_ID))
{
return std::string();
}

return BaseMIDIPortName( strName, nPortID);
}


// The four ports of one surface, as names to compare
struct SurfaceRoute
{
std::wstring wstrSurfaceName;
std::string strHardwareIn, strHardwareOut, strDisplayIn, strDisplayOut;
};


inline SurfaceRoute MakeSurfaceRoute( const std::wstring & wstrSurfaceName,
	const std::string & strHardwareInName, int nHardwareInID,
	const std::string & strHardwareOutName, int nHardwareOutID,
	const std::string & strDisplayInName, int nDisplayInID,
	const std::string & strDisplayOutName, int nDisplayOutID)
{
SurfaceRoute myRoute;
myRoute.wstrSurfaceName = wstrSurfaceName;
myRoute.strHardwareIn = RoutePortName( strHardwareInName, nHardwareInID);
myRoute.strHardwareOut = RoutePortName( strHardwareOutName, nHardwareOutID);
myRoute.strDisplayIn = RoutePortName( strDisplayInName, nDisplayInID);
myRoute.strDisplayOut = RoutePortName( strDisplayOutName, nDisplayOutID);
return myRoute;
}


// Port roles, as they appear in messages
const std::string strRouteHardwareIn = "hardware input port";
const std::string strRouteHardwareOut = "hardware output port";
const std::string strRouteDisplayIn = "display input port";
const std::string strRouteDisplayOut = "display output port";

// Why each clash within one surface is a problem
const std::string strLoopHardwareInOut = "SurfaceReader would send your controller's messages back to where they came from. The hardware output port should be one your DAW receives from, not your controller.";
const std::string strLoopDisplayInOut = "SurfaceReader would send your DAW's feedback back to where it came from. The display output port should be your controller.";
const std::string strLoopHardwareOutDisplayIn = "SurfaceReader would receive its own messages back from your DAW's port. These two need different ports, for example two separate loopMIDI ports: one from SurfaceReader to the DAW, and one from the DAW to SurfaceReader.";
const std::string strLoopHardwareInDisplayIn = "SurfaceReader would treat the same messages as coming from both your controller and your DAW. The hardware input port should be your controller, and the display input port should be the port your DAW sends to.";
const std::string strLoopHardwareOutDisplayOut = "SurfaceReader would send your controller's messages and your DAW's feedback to the same place. The hardware output port should be one your DAW receives from, and the display output port should be your controller.";
const std::string strLoopOtherSurface = "Messages that one surface sends would be received by the other, which can create a MIDI loop between them. Each surface needs its own ports.";


inline std::string RouteQuoted( const std::string & strName)
{
return "\"" + strName + "\"";
}


inline void CheckRoutePair( const std::string & strFirst, const std::string & strFirstRole,
	const std::string & strSecond, const std::string & strSecondRole,
	const std::string & strWhy, std::vector <std::string> & vProblems)
{
if ((strFirst.empty() == false) && (strFirst == strSecond))
{
vProblems.push_back( "The " + strFirstRole + " and the " + strSecondRole + " are both "
	+ RouteQuoted( strFirst) + ". " + strWhy);
}
}


// Find ports in one surface that would create a MIDI loop.
// Messages are plain sentences in UTF-8, one per problem.
inline std::vector <std::string> FindSurfaceLoops( const SurfaceRoute & myRoute)
{
std::vector <std::string> vProblems;
CheckRoutePair( myRoute.strHardwareOut, strRouteHardwareOut, myRoute.strDisplayIn, strRouteDisplayIn, strLoopHardwareOutDisplayIn, vProblems);
CheckRoutePair( myRoute.strHardwareIn, strRouteHardwareIn, myRoute.strHardwareOut, strRouteHardwareOut, strLoopHardwareInOut, vProblems);
CheckRoutePair( myRoute.strDisplayIn, strRouteDisplayIn, myRoute.strDisplayOut, strRouteDisplayOut, strLoopDisplayInOut, vProblems);
CheckRoutePair( myRoute.strHardwareIn, strRouteHardwareIn, myRoute.strDisplayIn, strRouteDisplayIn, strLoopHardwareInDisplayIn, vProblems);
CheckRoutePair( myRoute.strHardwareOut, strRouteHardwareOut, myRoute.strDisplayOut, strRouteDisplayOut, strLoopHardwareOutDisplayOut, vProblems);
return vProblems;
}


// Find ports that one surface sends to and another receives from.
inline std::vector <std::string> FindLoopsBetweenSurfaces( const SurfaceRoute & myRoute, const SurfaceRoute & otherRoute)
{
std::vector <std::string> vProblems;
std::string strOtherName( wxString( otherRoute.wstrSurfaceName).ToUTF8().data());

const std::pair <const std::string *, const std::string *> myPorts[] =
{
{ &myRoute.strHardwareIn, &strRouteHardwareIn },
{ &myRoute.strDisplayIn, &strRouteDisplayIn },
{ &myRoute.strHardwareOut, &strRouteHardwareOut },
{ &myRoute.strDisplayOut, &strRouteDisplayOut }
};

const std::pair <const std::string *, const std::string *> otherPorts[] =
{
{ &otherRoute.strHardwareIn, &strRouteHardwareIn },
{ &otherRoute.strDisplayIn, &strRouteDisplayIn },
{ &otherRoute.strHardwareOut, &strRouteHardwareOut },
{ &otherRoute.strDisplayOut, &strRouteDisplayOut }
};

// The first two of each list are inputs, the last two outputs.
// A clash matters when one surface's input is the other's output.
for (int nMine = 0; nMine < 4; nMine++)
{
for (int nOther = 0; nOther < 4; nOther++)
{
bool blnMineIsInput = (nMine < 2);
bool blnOtherIsInput = (nOther < 2);

if ((blnMineIsInput != blnOtherIsInput)
	&& (myPorts[ nMine].first->empty() == false)
	&& (*myPorts[ nMine].first == *otherPorts[ nOther].first))
{
vProblems.push_back( "The " + *myPorts[ nMine].second + " of this surface, " + RouteQuoted( *myPorts[ nMine].first)
	+ ", is also the " + *otherPorts[ nOther].second + " of the surface " + RouteQuoted( strOtherName)
	+ ". " + strLoopOtherSurface);
}
}
}

return vProblems;
}


// All the loop problems for a surface, within itself and with the other surfaces.
inline std::vector <std::string> FindRoutingProblems( const SurfaceRoute & myRoute, const std::vector <SurfaceRoute> & otherRoutes)
{
std::vector <std::string> vProblems = FindSurfaceLoops( myRoute);

for (const SurfaceRoute & otherRoute : otherRoutes)
{
std::vector <std::string> vMore = FindLoopsBetweenSurfaces( myRoute, otherRoute);
vProblems.insert( vProblems.end(), vMore.begin(), vMore.end());
}

return vProblems;
}


// One message listing the problems, with a blank line between them.
inline std::string JoinRoutingProblems( const std::vector <std::string> & vProblems)
{
std::string strOut;

for (const std::string & strProblem : vProblems)
{
if (strOut.empty() == false)
{
strOut.append( "\n\n");
}

strOut.append( strProblem);
}

return strOut;
}


// Detects MIDI loops while SurfaceReader is running.
//
// Every message SurfaceReader passes on is remembered for a moment. A message that arrives
// identical to one SurfaceReader sent within that moment is treated as the same message coming
// back, one generation later. Normal feedback stops after one return: a button press goes to the
// DAW, and the message lighting its LED comes back once, then goes to the controller, which
// doesn't send it back. In a loop the same message keeps coming back and its generation keeps
// rising. A flood of messages, far more than a control surface sends, also counts as a loop.
//
// Which way a message came back matters. Sent to the DAW on the hardware output and back on the
// display input is normal feedback, which can take a while, so it counts for longer.
// Any other return never happens in a working setup: a port echoing straight back, or the
// controller sending back what it was sent. Every loop has at least one of those, and through a
// virtual port or a cable they come back within a few milliseconds. So they only count when that
// fast, which a person tapping a button, or a DAW repeating a meter level, can't keep doing.
//
// The guard is shared by a surface's two input callbacks, which can run on different threads.
class MIDILoopGuard
{
public:
typedef std::chrono::steady_clock Clock;

// A surface's two paths: controller to DAW, and DAW to controller
enum Path
{
HardwarePath,
DisplayPath
};

enum Verdict
{
Forward,     // Pass the message on as usual
Ignore,      // Forwarding is paused: drop the message
LoopFound,   // This message showed a loop: forwarding is now paused
FloodFound   // This message showed a flood: forwarding is now paused
};

// How soon a message must come back to count: normal DAW feedback, and any other route.
// Then how many returns make a loop, and how many messages a second make a flood.
static constexpr std::chrono::milliseconds FEEDBACK_WINDOW{ 100 };
static constexpr std::chrono::milliseconds ECHO_WINDOW{ 8 };
static const int GENERATION_LIMIT = 16;
static const int FLOOD_LIMIT = 3000;
static const size_t HISTORY_LIMIT = 256;

MIDILoopGuard()
	: blnPaused( false),
	nFloodCount( 0)
{}

// Call for every message received on a path's input, before passing it on.
// nGeneration is set to the number of times this message has come back; pass it to Sent.
Verdict Received( const std::vector <unsigned char> & vMessage, Path myPath, Clock::time_point tNow, int & nGeneration)
{
std::lock_guard <std::mutex> myLock( myMutex);
nGeneration = 0;

if (blnPaused)
{
return Ignore;
}

if ((nFloodCount == 0) || (tNow - tFloodStart >= std::chrono::seconds( 1)))
{
tFloodStart = tNow;
nFloodCount = 0;
}

if (++nFloodCount > FLOOD_LIMIT)
{
blnPaused = true;
return FloodFound;
}

if (IsTracked( vMessage) == false)
{
return Forward;
}

Prune( tNow);

for (auto it = vHistory.rbegin(); it != vHistory.rend(); ++it)
{
bool blnFeedback = ((it->myPath == HardwarePath) && (myPath == DisplayPath));
Clock::duration tWindow = blnFeedback ? Clock::duration( FEEDBACK_WINDOW) : Clock::duration( ECHO_WINDOW);

if ((tNow - it->tSent <= tWindow) && (it->vBytes == vMessage))
{
nGeneration = it->nGeneration + 1;
break;
}
}

if (nGeneration >= GENERATION_LIMIT)
{
blnPaused = true;
return LoopFound;
}

return Forward;
}

// Call after passing a message on through a path's output, with the generation Received gave it.
void Sent( const std::vector <unsigned char> & vMessage, Path myPath, Clock::time_point tNow, int nGeneration)
{
if (IsTracked( vMessage) == false)
{
return;
}

std::lock_guard <std::mutex> myLock( myMutex);
Prune( tNow);
vHistory.push_back( SentMessage{ vMessage, myPath, tNow, nGeneration });

if (vHistory.size() > HISTORY_LIMIT)
{
vHistory.pop_front();
}
}

bool IsPaused()
{
std::lock_guard <std::mutex> myLock( myMutex);
return blnPaused;
}

// Start passing messages on again, forgetting what was sent before.
void Resume()
{
std::lock_guard <std::mutex> myLock( myMutex);
blnPaused = false;
nFloodCount = 0;
vHistory.clear();
}

private:
struct SentMessage
{
std::vector <unsigned char> vBytes;
Path myPath;
Clock::time_point tSent;
int nGeneration;
};

// Real-time messages such as clock and active sensing are sent independently by both
// the controller and the DAW, so identical ones don't mean a message came back.
static bool IsTracked( const std::vector <unsigned char> & vMessage)
{
return ((vMessage.empty() == false) && (vMessage[ 0] < MIDI_REALTIME));
}

void Prune( Clock::time_point tNow)
{
while ((vHistory.empty() == false) && (tNow - vHistory.front().tSent > FEEDBACK_WINDOW))
{
vHistory.pop_front();
}
}

std::mutex myMutex;
bool blnPaused;
int nFloodCount;
Clock::time_point tFloodStart;
std::deque <SentMessage> vHistory;
};

#endif  // MIDI_ROUTING_H
