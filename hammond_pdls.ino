/************************************************
  hammond_pdls.ino
  Arduino code for Hammond Concorde Pedalboard
  09/10/2025 - Dave Stauffer
*************************************************/
//#define DEBUG                 1
#define PEDALCOUNT 25
#define BASEINPUT 22

//#define DEBUG                 1
//#include <MIDI.h>
#include <MIDI.h> // MIDI library (by Forty Seven Effects) >> https://github.com/FortySevenEffects/arduino_midi_library/releases/tag/4.3.1
#include <EEPROM.h>
MIDI_CREATE_DEFAULT_INSTANCE();


// Pin Definitions

// The 74HC595 uses a serial communication
// link which has three pins
const int clock = 9;
const int latch = 10;
const int data = 11;
const long ttyMidiRate = 19200;


const int base_midi = 36;	//C1 (MIDDLE C, note #60=C3)
 
boolean lastPedalState[PEDALCOUNT];
int midiChannel = 8;	// MIDI Channel #8
 
int maxVelocity = 127;
int chanAddress = 20;
//int noteOnCmd = 0x90 + midi_channel;  //0x91 for MIDI Channel #2

//struct MySettings : public midi::DefaultSettings
//{
//   static const long BaudRate = 19200;	// For Hairless MIDI operation
//};
//MIDI_CREATE_CUSTOM_INSTANCE(HardwareSerial, Serial, midiA, MySettings);
 

void setup() {
pinMode(LED_BUILTIN, OUTPUT);
	for (int ii=0; ii<PEDALCOUNT; ii++) {
	  pinMode(BASEINPUT+ii, INPUT);
	  lastPedalState[ii]=false;
	}  

//    midiA.begin(MIDI_CHANNEL_OMNI);
//	Serial.begin(9600);
  Serial.begin(31250); // 115200 for hairless - 31250 for MOCO lufa
	MIDI.begin (); // MIDI START
// Uncomment this block to clear EPROM
// for (int i = 0; i < EEPROM.length(); i++) {
// 	EEPROM.write(i, 0);
// }
// Check for ChanAdress value in EEPROM address 0
  chanAddress = EEPROM.read(0);
	#ifdef DEBUG
		Serial.print("Read Channel Address = ");
		Serial.println(chanAddress);
	#endif
	if (chanAddress==0) {
		#ifdef DEBUG
			Serial.print("Midi channel has not yet been stored, initializing at ");
			Serial.println(midiChannel);
		#endif
		chanAddress = 20;
		EEPROM.write(0, chanAddress);
		EEPROM.write(chanAddress, midiChannel);
	} else {
		midiChannel = EEPROM.read(chanAddress);
		#ifdef DEBUG
			Serial.print("Stored Midi channel = ");
			Serial.println(midiChannel);
		#endif
	}
// Check for pedal pressed down corresponding to change to midi channel 
// Valid for first 16 pedals, corresponding to midi channels 1-16 
  for (int ii=0; ii<15; ii++) {
    int newStatus = digitalRead(BASEINPUT+ii);
		if(newStatus==HIGH) {
			midiChannel = ii+1;
			#ifdef DEBUG
				Serial.print("New Stored Midi channel = ");
				Serial.println(midiChannel);
			#endif
			EEPROM.write(chanAddress, midiChannel);
// Flash LED the number of times corresponding to the new Midi Channel #
			for (int jj = 0; jj< midiChannel; jj++) {
				digitalWrite(LED_BUILTIN, HIGH);
				delay(500);
				digitalWrite(LED_BUILTIN, LOW);
			}
			break;
		}
	}	
}
 
void loop() {
  for (int ii=0; ii<PEDALCOUNT; ii++) {
    int newStatus = digitalRead(BASEINPUT+ii);
		if(newStatus!=lastPedalState[ii]) {
			if(newStatus==LOW) {
				#ifdef DEBUG
					Serial.print("Pedal Released, pin:");
					Serial.println(BASEINPUT+ii);
					digitalWrite(LED_BUILTIN, HIGH);
				#else
				  MIDI.sendNoteOff(base_midi+ii, 0, midiChannel);
//					noteOff(midiChannel, base_midi+ii, 127);   // Channel 0, middle C, normal velocity
//					MidiUSB.flush();
				  
				#endif

			} else {
				#ifdef DEBUG
					Serial.print("Pedal Pressed, pin:");
					Serial.println(BASEINPUT+ii);
					digitalWrite(LED_BUILTIN, LOW);
				#else  
				  MIDI.sendNoteOn(base_midi+ii, 127, midiChannel);
//					noteOn(midiChannel, base_midi+ii, 127);   // Channel 0, middle C, normal velocity
//					MidiUSB.flush();
				#endif
			}
			lastPedalState[ii] = newStatus;
		}
	}
}


/*
Command	Meaning	# parameters	param 1	param 2
0x80	Note-off	2	key	velocity
MIDI.sendNoteOff(note, velocity, channel);
0x90	Note-on	2	key	veolcity
MIDI.sendNoteOn(note, velocity, channel);
0xA0	Aftertouch	2	key	touch
MIDI.sendAfterTouch(note, velocity, channel); 
0xB0	Continuous controller	2	controller #	controller value
MIDI.sendControlChange(note, velocity, channel);
0xC0	Patch change	2	instrument #	
0xD0	Channel Pressure	1	pressure
0xE0	Pitch bend	2	lsb (7 bits)	msb (7 bits)
MIDI.sendPitchBend(note, velocity, channel);
0xF0	(non-musical commands)			
MIDI.sendProgramChange(note, velocity, channel);
MIDI.sendPolyPressure(note, velocity, channel);
*/


