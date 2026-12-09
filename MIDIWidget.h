// MIDIWidget.h
//MidiWidget class.
//note: all functions are inlined where possible.

// #define _SCL_SECURE_NO_WARNINGS

#ifndef MIDIWIDGET_H
#define MIDIWIDGET_H

#pragma once


#include <atomic>
#include <vector>
#include <string>

#include "SRConstants.h"
#include "RBException.h"
#include "MIDI.h"
#include "MidiServices.h"
#include "MIDIRouting.h"

#include <rtmidi/RtMidi.h>

#include <boost/serialization/nvp.hpp>
#include <boost/serialization/access.hpp>

//Control surface Modes
enum Mode
	{
		ID_LIVE_MODE, //Live mode copying continues as normal.
	ID_ID_MODE, //anounce the function of buttons, etc. 
	ID_CONFIG_MODE,   // Gather message information to tie to a protocol
	ID_SCREEN_READER_MODE,    //perform screen reader functions
	ID_UNKNOWN_MODE   // Error trap
};


	//Widget class.

// RtMidi's Windows (WinMM) backend adds " <port index>" to every port name, and the index changes whenever
// ports are added or removed, so SurfaceReader matches ports on the name without it.
inline std::string PortBaseName( std::string strPortName)
{
#ifdef __WINDOWS__
	size_t nSpace = strPortName.find_last_of( ' ');
	if ((nSpace != std::string::npos)
		&& (nSpace + 1 < strPortName.size())
		&& (strPortName.find_first_not_of( "0123456789", nSpace + 1) == std::string::npos))
	{
		strPortName.erase( nSpace);
	}
#endif
	return strPortName;
}


// The index of the port with this name (ignoring RtMidi's index suffix), or -1
inline int FindPortByName( RtMidi & myMIDI, const std::string & strPortName)
{
	std::string strWanted = PortBaseName( strPortName);
	unsigned int nCount = myMIDI.getPortCount();
	for (unsigned int i = 0; i < nCount; i++)
	{
		if (PortBaseName( myMIDI.getPortName( i)) == strWanted)
		{
			return (int) i;
		}
	}
	return -1;
}

class MIDIWidget
{
public:
std::wstring GetLabel()
	{
		return wstrWidgetName;
}

void SetLabel( std::wstring wstrLabel)
	{
wstrWidgetName = wstrLabel;
}

int GetHardwareInID()
{
return nHardwareInPortID;
}

void SetHardwareInID( int nID)
{
nHardwareInPortID = nID;
}

std::string GetHardwareInName()
{
return strHardwareInPortName;
}

void SetHardwareInName( std::string strName)
{
strHardwareInPortName = strName;
}

int GetHardwareOutID()
{
return nHardwareOutPortID;
}

void SetHardwareOutID( int nID)
{
nHardwareOutPortID = nID;
}

std::string GetHardwareOutName()
{
return strHardwareOutPortName;
}

void SetHardwareOutName( std::string strName)
{
strHardwareOutPortName = strName;
}

int GetDisplayInID()
{
return nDisplayInPortID;
}

void SetDisplayInID( int nID)
{
nDisplayInPortID = nID;
}

std::string GetDisplayInName()
{
return strDisplayInPortName;
}

void SetDisplayInName( std::string strName)
{
strDisplayInPortName = strName;
}

int GetDisplayOutID()
{
return nDisplayOutPortID;
}

void SetDisplayOutID( int nID)
{
nDisplayOutPortID = nID;
}

std::string GetDisplayOutName()
{
return strDisplayOutPortName;
}

void SetDisplayOutName( std::string strName)
{
strDisplayOutPortName = strName;
}

std::vector <std::string> GetPortErrors()
	{
return vErrors;
}

void ClearPortErrors()
	{
		vErrors.clear();
}


std::wstring GetModeDescription( Mode myMode)
{
switch (myMode)
{
case ID_LIVE_MODE:
	{
	return wstrLiveMode;
}
	break;

case 	ID_ID_MODE:
	{
return wstrIDMode;
}
	break;

case 	ID_CONFIG_MODE:
	{
return wstrConfigMode;
}
	break;

case ID_SCREEN_READER_MODE:
	{
	return wstrScreenReaderMode;
}
	break;

default:
{
std::wstring wstrDefault;
wstrDefault.clear();
	return wstrDefault;
}
break;
} // end switch
}


protected:
	// internal storage
	std::wstring wstrWidgetName;
		  int nHardwareInPortID, nHardwareOutPortID, nDisplayInPortID, nDisplayOutPortID;
std::string strHardwareInPortName, strHardwareOutPortName, strDisplayInPortName, strDisplayOutPortName;
// The current mode on a widget-by-widget basis. Atomic: the MIDI input thread reads it while the UI changes it.
std::atomic <Mode> WidgetMode;

// Error strings
std::vector <std::string> vErrors;

// MIDI devices
RtMidiIn * m_HardwareMIDIIn, * m_DisplayMIDIIn;
RtMidiOut * m_HardwareMIDIOut, * m_DisplayMIDIOut;

// MIDI message buffers
std::vector <unsigned char> vHardwareMessage, vDisplayMessage;

friend std::ostream & operator<<( std::ostream &os, const MIDIWidget &MW);
friend std::istream & operator>>( std::istream &is, const MIDIWidget &MW);
friend class boost::serialization::access;
	template<class Archive> 
		void serialize(Archive & ar, const unsigned int version)
	{
//serialize the widget name and ports.
		const char* WidgetNameTag ="WidgetName";
		ar & boost::serialization::make_nvp(WidgetNameTag, wstrWidgetName);
		const char* HardwareInPortTag ="HardwareInPort";
		ar & boost::serialization::make_nvp(HardwareInPortTag, nHardwareInPortID);
	const char* HardwareInPortNameTag ="HardwareInPortName";
ar & boost::serialization::make_nvp(HardwareInPortNameTag, strHardwareInPortName);
const char* HardwareOutPortTag ="HardwareOutPort";
		ar & boost::serialization::make_nvp(HardwareOutPortTag, nHardwareOutPortID);
const char* HardwareOutPortNameTag ="HardwareOutPortName";
ar & boost::serialization::make_nvp(HardwareOutPortNameTag, strHardwareOutPortName);
		const char* DisplayInPortTag ="DisplayInPort";
		ar & boost::serialization::make_nvp(DisplayInPortTag, nDisplayInPortID);
const char* DisplayInPortNameTag ="DisplayInPortName";
ar & boost::serialization::make_nvp(DisplayInPortNameTag, strDisplayInPortName);
		const char* DisplayOutPortTag ="DisplayOutPort";
		ar & boost::serialization::make_nvp(DisplayOutPortTag, nDisplayOutPortID);
const char* DisplayOutPortNameTag ="DisplayOutPortName";
ar & boost::serialization::make_nvp(DisplayOutPortNameTag, strDisplayOutPortName);
	const char* WidgetModeTag ="WidgetMode";
// Serialized through a plain copy, since an atomic can't be; the saved format is unchanged
Mode mySavedMode = WidgetMode.load();
ar & boost::serialization::make_nvp(WidgetModeTag, mySavedMode);
WidgetMode.store( mySavedMode);
}

public:
	MIDIWidget()
	{
		wstrWidgetName.clear();
	nHardwareInPortID =-1;
nHardwareOutPortID =-1;
nDisplayInPortID =-1;
nDisplayOutPortID =-1;
	SetWidgetMode(Mode(ID_LIVE_MODE));
	
	m_HardwareMIDIIn = 0;
	m_HardwareMIDIOut = 0;
m_DisplayMIDIIn = 0;
m_DisplayMIDIOut = 0;

	// RtMidi constructors
    try 
	{
m_HardwareMIDIIn = new RtMidiIn();
m_HardwareMIDIOut = new RtMidiOut();
    	m_DisplayMIDIIn = new RtMidiIn();
m_DisplayMIDIOut = new RtMidiOut();
    	} 
catch ( RtMidiError &error ) 
{
throw RBException( error.getMessage());	
}
}
		
	MIDIWidget(std::wstring wstrName)
		:
	wstrWidgetName( wstrName),
	nHardwareInPortID( -1),
nHardwareOutPortID( -1),
nDisplayInPortID( -1),
nDisplayOutPortID( -1),
m_HardwareMIDIIn( 0),
	m_HardwareMIDIOut( 0),
m_DisplayMIDIIn( 0),
m_DisplayMIDIOut( 0)
{
			// RtMidi constructors
    try 
	{
m_HardwareMIDIIn = new RtMidiIn();
m_HardwareMIDIOut = new RtMidiOut();
    	m_DisplayMIDIIn = new RtMidiIn();
m_DisplayMIDIOut = new RtMidiOut();
    	} 
catch ( RtMidiError &error ) 
{
throw RBException( error.getMessage());	
}
SetWidgetMode(Mode(ID_LIVE_MODE));
	}

		MIDIWidget(std::wstring wstrName, int nHWIn, int nHWOut, int nDisplayIn, int nDisplayOut)
			:
			wstrWidgetName( wstrName),
	nHardwareInPortID( nHWIn),
nHardwareOutPortID( nHWOut),
nDisplayInPortID( nDisplayIn),
nDisplayOutPortID( nDisplayOut),
	m_HardwareMIDIIn( 0),
	m_HardwareMIDIOut( 0),
m_DisplayMIDIIn( 0),
m_DisplayMIDIOut( 0)
			{
// RtMidi constructors
    try 
	{
m_HardwareMIDIIn = new RtMidiIn();
m_HardwareMIDIOut = new RtMidiOut();
    	m_DisplayMIDIIn = new RtMidiIn();
m_DisplayMIDIOut = new RtMidiOut();
    	} 
catch ( RtMidiError &error ) 
{
throw RBException( error.getMessage());	
}

SetWidgetMode(Mode(ID_LIVE_MODE));
	}

~MIDIWidget()
{
												delete m_HardwareMIDIIn;
delete m_HardwareMIDIOut;
delete m_DisplayMIDIIn;
delete m_DisplayMIDIOut;
}

	
	//WidgetMode functions.
Mode GetWidgetMode()
{
	return WidgetMode.load();
}


void SetWidgetMode( Mode NewMode)
{
	WidgetMode.store( NewMode);
	return;
}

// The surface's ports as names to compare when checking for MIDI loops
SurfaceRoute GetRoute()
{
return MakeSurfaceRoute( wstrWidgetName,
	strHardwareInPortName, nHardwareInPortID,
	strHardwareOutPortName, nHardwareOutPortID,
	strDisplayInPortName, nDisplayInPortID,
	strDisplayOutPortName, nDisplayOutPortID);
}


// Find the current number of a saved port, matching it by name.
// The saved number only decides between ports with the same name, such as two identical devices.
// A surface saved without a port name falls back to the saved number.
// Returns -1 if the port isn't available.
static int FindMIDIPort( RtMidi & myMIDI, const std::string & strSavedName, int nSavedID)
{
unsigned int nCount = myMIDI.getPortCount();

if (strSavedName.empty())
{
if ((nSavedID >= 0) && ((unsigned int) nSavedID < nCount))
{
return nSavedID;
}

return -1;
}

std::string strWanted = BaseMIDIPortName( strSavedName, nSavedID);
int nFirstMatch = -1;

for (unsigned int nID = 0; nID < nCount; nID++)
{
if (BaseMIDIPortName( myMIDI.getPortName( nID), nID) == strWanted)
{
if ((int) nID == nSavedID)
{
return nSavedID;
}

if (nFirstMatch < 0)
{
nFirstMatch = nID;
}
}
}

return nFirstMatch;
}

// The name of this surface's virtual port: "<surface> display" or "<surface> hardware"
std::string VirtualPortName( const std::string & strSuffix)
{
#ifdef __WINDOWS__
	// UTF-8, like the port names RtMidi and the Windows MIDI Services helper use. The surface name is shortened
	// if need be, so the whole name fits WinMM's limit and " hardware" and " display" always stay distinct.
	std::string strSurface( wxString( wstrWidgetName).utf8_str());
	return MidiServices::FitPortName( strSurface, MidiServices::nMaxPortName - strSuffix.size()) + strSuffix;
#else
	return wxString( wstrWidgetName).ToStdString() + strSuffix;
#endif
}


//Open ports.

		bool OpenHardwareInput( int nInputID)
{
try 
 {
	m_HardwareMIDIIn->openPort( nInputID);
// Don't ignore sysex, timing, or active sensing messages.
m_HardwareMIDIIn->ignoreTypes( false, false, false );
} 
	catch ( RtMidiError &error ) 
	{
    #ifdef __WINDOWS__ 
 OutputDebugStringA( error.what());
					#endif

 throw RBException( error.getMessage());
	return false;
	}
	return true;
}


bool OpenDisplayInput( int nInputID)
{
try
	{
if ((nInputID == VP_PORT_ID) || (nInputID == MS_PORT_ID))
{
// The DAW's end: the surface's own virtual port, or the loopMIDI port it replaced
std::string strName = (nInputID == VP_PORT_ID) ? VirtualPortName( strVirtualInSuffix) : strDisplayInPortName;
#ifdef __WINDOWS__
// SurfaceReader's end of the surface's loopback; SurfaceFrame makes sure the loopback exists
std::string strOwnPort = MidiServices::SurfaceReaderPortName( strName);
int nPort = FindPortByName( *m_DisplayMIDIIn, strOwnPort);
if (nPort < 0)
{
	throw RBException( "Windows MIDI Services port not found: " + strOwnPort);
}
m_DisplayMIDIIn->openPort( nPort);
#else
m_DisplayMIDIIn->openVirtualPort( strName);
#endif
// Don't ignore sysex, timing, or active sensing messages.
    m_DisplayMIDIIn->ignoreTypes( false, false, false );
}
else	
{
m_DisplayMIDIIn->openPort( nInputID);
// Don't ignore sysex, timing, or active sensing messages.
    m_DisplayMIDIIn->ignoreTypes( false, false, false );
}
} 
	catch ( RtMidiError &error ) 
	{
    #ifdef __WINDOWS__ 
 OutputDebugStringA( error.what());
					#endif
		throw RBException( error.getMessage());
return false;
	}
	return true;
}


bool OpenHardwareOutput( int nOutputID)
{
try 
	{
if ((nOutputID == VP_PORT_ID) || (nOutputID == MS_PORT_ID))
{
std::string strName = (nOutputID == VP_PORT_ID) ? VirtualPortName( strVirtualOutSuffix) : strHardwareOutPortName;
#ifdef __WINDOWS__
std::string strOwnPort = MidiServices::SurfaceReaderPortName( strName);
int nPort = FindPortByName( *m_HardwareMIDIOut, strOwnPort);
if (nPort < 0)
{
	throw RBException( "Windows MIDI Services port not found: " + strOwnPort);
}
m_HardwareMIDIOut->openPort( nPort);
#else
m_HardwareMIDIOut->openVirtualPort( strName);
#endif
}
else
{
		m_HardwareMIDIOut->openPort( nOutputID);
}
}
catch ( RtMidiError &error ) 
	{
    #ifdef __WINDOWS__ 
 OutputDebugStringA( error.what());
					#endif

 throw RBException( error.getMessage());
return false;
	}
	return true;
}


bool OpenDisplayOutput( int nOutputID)
{
try 
	{
m_DisplayMIDIOut->openPort( nOutputID);
}
	catch ( RtMidiError &error )
	{
    #ifdef __WINDOWS__ 
 OutputDebugStringA( error.what());
					#endif

 throw RBException( error.getMessage());
return false;
	}
	return true;
}


bool CloseHardwareInput()
{
		try
			{
				m_HardwareMIDIIn->closePort();
		}
catch ( RtMidiError &error ) 
{
throw RBException( error.getMessage());
wxMessageBox( error.getMessage(),                wstrAppTitle, wxOK | wxICON_ERROR);
return false;
}
return true;
}

bool CloseHardwareOutput()
{
		try
			{
m_HardwareMIDIOut->closePort();
		}
catch ( RtMidiError &error ) 
{
throw RBException( error.getMessage());
wxMessageBox( error.getMessage(),                wstrAppTitle, wxOK | wxICON_ERROR);
return false;
}
return true;
}

bool CloseDisplayInput()
{
		try
			{
				m_DisplayMIDIIn->closePort();
		}
catch ( RtMidiError &error ) 
{
throw RBException( error.getMessage());
wxMessageBox( error.getMessage(),                wstrAppTitle, wxOK | wxICON_ERROR);
return false;
}
return true;
}

bool CloseDisplayOutput()
{
		try
			{
m_DisplayMIDIOut->closePort();
		}
		catch ( RtMidiError &error ) 
{
throw RBException( error.getMessage());
wxMessageBox( error.getMessage(),                wstrAppTitle, wxOK | wxICON_ERROR);
  return false;
		}
		
		return true;
}
		
	
// Find a saved port among the ports available now, and update its number and name to the current ones.
// Returns false, with an explanation in vErrors, if the port isn't available.
bool FindSavedPort( RtMidi * pMIDI, int & nPortID, std::string & strPortName, const std::string & strPortLabel, const std::string & strMenuPath)
{
if ((nPortID == VP_PORT_ID) || (nPortID == MS_PORT_ID))
{
#ifdef __WINDOWS__
// A virtual port, or one that replaced a loopMIDI port, is a Windows MIDI Services loopback
if (MidiServices::IsAvailable() == false)
{
vErrors.push_back( strPortLabel + strMidiServicesPortUnavailable + strMenuPath + strPortChooseAgain);
return false;
}
#endif

// SurfaceReader opens its own end of this port, by name
return true;
}

int nFoundID = -1;

try
{
nFoundID = FindMIDIPort( *pMIDI, strPortName, nPortID);

if (nFoundID >= 0)
{
nPortID = nFoundID;
strPortName = pMIDI->getPortName( nFoundID);
return true;
}
}
catch ( RtMidiError &error )
{
vErrors.push_back( strPortLabel + strPortListError + error.getMessage());
return false;
}

if (strPortName.empty())
{
vErrors.push_back( strPortLabel + strPortNotChosenError + strMenuPath + strFullStop);
}
else
{
vErrors.push_back( strPortLabel + strQuote + BaseMIDIPortName( strPortName, nPortID) + strQuote
	+ strPortNotFoundError + strMenuPath + strPortChooseAgain);
}

return false;
}


std::string PortOpenErrorMessage( const std::string & strPortLabel, const std::string & strPortName, int nPortID, const std::string & strMenuPath, const RBException & myException)
{
#ifdef __WINDOWS__
OutputDebugString( myException.what());
#endif

std::string strOut = strPortLabel;

if (nPortID != VP_PORT_ID)
{
strOut.append( strQuote + BaseMIDIPortName( strPortName, nPortID) + strQuote);
}
else
{
strOut.append( strVirtualPortName);
}

strOut.append( strPortOpenFailedError + strMenuPath + strPortChooseAgain);
strOut.append( strPortErrorWas + std::string( wxString( myException.what()).ToUTF8().data()));
return strOut;
}


// Open the hardware ports by name. Their numbers can change when devices are added or removed.
bool OpenHardwareThru()
{
bool blnInput = FindSavedPort( m_HardwareMIDIIn, nHardwareInPortID, strHardwareInPortName, strHardwareInError, strHardwareMenuPath);
bool blnOutput = FindSavedPort( m_HardwareMIDIOut, nHardwareOutPortID, strHardwareOutPortName, strHardwareOutError, strHardwareMenuPath);

if ((blnInput == false) || (blnOutput == false))
{
return false;
}

try
{
blnOutput = OpenHardwareOutput( nHardwareOutPortID);
}
catch ( RBException &myException)
{
vErrors.push_back( PortOpenErrorMessage( strHardwareOutError, strHardwareOutPortName, nHardwareOutPortID, strHardwareMenuPath, myException));
blnOutput = false;
}

try
{
blnInput = OpenHardwareInput( nHardwareInPortID);
}
catch ( RBException &myException)
{
vErrors.push_back( PortOpenErrorMessage( strHardwareInError, strHardwareInPortName, nHardwareInPortID, strHardwareMenuPath, myException));
blnInput = false;
}

return (blnInput && blnOutput);
}


// Open the display ports by name. Their numbers can change when devices are added or removed.
bool OpenDisplayThru()
{
bool blnInput = FindSavedPort( m_DisplayMIDIIn, nDisplayInPortID, strDisplayInPortName, strDisplayInError, strDisplayMenuPath);
bool blnOutput = FindSavedPort( m_DisplayMIDIOut, nDisplayOutPortID, strDisplayOutPortName, strDisplayOutError, strDisplayMenuPath);

if ((blnInput == false) || (blnOutput == false))
{
return false;
}

try
{
blnOutput = OpenDisplayOutput( nDisplayOutPortID);
}
catch ( RBException &myException)
{
vErrors.push_back( PortOpenErrorMessage( strDisplayOutError, strDisplayOutPortName, nDisplayOutPortID, strDisplayMenuPath, myException));
blnOutput = false;
}

try
{
blnInput = OpenDisplayInput( nDisplayInPortID);
}
catch ( RBException &myException)
{
vErrors.push_back( PortOpenErrorMessage( strDisplayInError, strDisplayInPortName, nDisplayInPortID, strDisplayMenuPath, myException));
blnInput = false;
}

return (blnInput && blnOutput);
}
	
		
bool CloseHardwareThru()
		{
bool blnResult = CloseHardwareInput();
blnResult = CloseHardwareOutput();
return blnResult;
				}

		bool CloseDisplayThru()
{
		bool blnResult = CloseDisplayInput();
blnResult = CloseDisplayOutput();
return blnResult;
				}

		//get messages.
		std::vector <unsigned char> GetHardwareMessage()
		{
			return vHardwareMessage;
		}

		
		std::vector <unsigned char> GetDisplayMessage()
		{
return vDisplayMessage;
		}
};
#endif