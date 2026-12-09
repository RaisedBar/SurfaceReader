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

#endif  // MIDI_ROUTING_H
