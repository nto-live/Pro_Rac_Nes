/**
 * midi2famitone.js
 * Converts a MIDI file to FamiTone2 assembly format.
 * Targets the TMNT title theme, remixed slightly for Protection Racket.
 * 
 * FamiTone2 note encoding:
 *   $00 = rest (one frame)
 *   $BF = end of silence (rest for one full note period)
 *   Duration byte: $80 | (frames-1)  -- sets current duration
 *   Note byte: 0..71 = NES note index (A0=0 ... B8=71)
 *   $FD .word addr = loop
 *   $FF .byte count .word addr = repeat block count times
 * 
 * NES APU note table (FamiTone2 indices, 0-based):
 *   Octave 2: A=0  A#=1  B=2
 *   Octave 3: C=3  C#=4  D=5  D#=6  E=7  F=8  F#=9  G=10  G#=11  A=12 A#=13 B=14
 *   Octave 4: C=15 C#=16 D=17 D#=18 E=19 F=20 F#=21 G=22  G#=23  A=24 A#=25 B=26
 *   Octave 5: C=27 C#=28 D=29 D#=30 E=31 F=32 F#=33 G=34  G#=35  A=36 A#=37 B=38
 *   Octave 6: C=39 C#=40 D=41 D#=42 E=43 F=44 F#=45 G=46  G#=47  A=48 A#=49 B=50
 *   Octave 7: C=51 C#=52 D=53 D#=54 E=55 F=56 F#=57 G=58  G#=59  A=60 A#=61 B=62
 *   Octave 8: C=63 C#=64 D=65 D#=66 E=67 F=68 F#=69 G=70  G#=71  A=72
 */

const fs = require('fs');
const path = require('path');

// --- MIDI Parser ---
function parseMidi(buf) {
    let pos = 0;
    function readU32() { const v = (buf[pos]<<24)|(buf[pos+1]<<16)|(buf[pos+2]<<8)|buf[pos+3]; pos+=4; return v; }
    function readU16() { const v = (buf[pos]<<8)|buf[pos+1]; pos+=2; return v; }
    function readU8()  { return buf[pos++]; }
    function readVLQ() {
        let v = 0;
        let b;
        do { b = readU8(); v = (v<<7)|(b&0x7F); } while (b&0x80);
        return v;
    }

    // Header
    if (buf.slice(0,4).toString() !== 'MThd') throw new Error('Not a MIDI file');
    pos = 4;
    const hdrLen = readU32();
    const format = readU16();
    const numTracks = readU16();
    const tpqn = readU16(); // ticks per quarter note
    pos = 8 + hdrLen;

    const tracks = [];
    for (let t = 0; t < numTracks; t++) {
        if (buf.slice(pos, pos+4).toString() !== 'MTrk') throw new Error(`Track ${t} missing MTrk`);
        pos += 4;
        const trackLen = readU32();
        const trackEnd = pos + trackLen;
        
        const events = [];
        let tick = 0;
        let runningStatus = 0;
        
        while (pos < trackEnd) {
            const delta = readVLQ();
            tick += delta;
            
            let statusByte = buf[pos];
            if (statusByte & 0x80) {
                runningStatus = statusByte;
                pos++;
            } else {
                statusByte = runningStatus;
            }
            
            const type = statusByte >> 4;
            const ch = statusByte & 0x0F;
            
            if (type === 0x9) { // Note On
                const note = readU8();
                const vel = readU8();
                if (vel === 0) {
                    events.push({ tick, type: 'noteOff', ch, note });
                } else {
                    events.push({ tick, type: 'noteOn', ch, note, vel });
                }
            } else if (type === 0x8) { // Note Off
                const note = readU8();
                const vel = readU8();
                events.push({ tick, type: 'noteOff', ch, note });
            } else if (type === 0xA) { readU8(); readU8(); } // Aftertouch
            else if (type === 0xB) { readU8(); readU8(); } // CC
            else if (type === 0xC) { readU8(); } // Program change
            else if (type === 0xD) { readU8(); } // Channel pressure
            else if (type === 0xE) { readU8(); readU8(); } // Pitch bend
            else if (statusByte === 0xFF) { // Meta event
                const metaType = readU8();
                const metaLen = readVLQ();
                if (metaType === 0x51) { // Tempo
                    const uspq = (buf[pos]<<16)|(buf[pos+1]<<8)|buf[pos+2];
                    events.push({ tick, type: 'tempo', uspq });
                }
                pos += metaLen;
            } else if (statusByte === 0xF0 || statusByte === 0xF7) { // SysEx
                const sysexLen = readVLQ();
                pos += sysexLen;
            } else {
                pos++; // skip unknown
            }
        }
        pos = trackEnd;
        tracks.push({ events, tpqn });
    }
    return { format, tpqn, tracks };
}

function midiNoteToFT2(midiNote) {
    let ft2Note = midiNote - 20;
    if (ft2Note < 1) {
        while (ft2Note < 1) ft2Note += 12;
    }
    if (ft2Note > 63) {
        while (ft2Note > 63) ft2Note -= 12;
    }
    return ft2Note;
}

function drumPriority(midiNote) {
    if (midiNote === 42 || midiNote === 44 || midiNote === 46 || midiNote === 49 || midiNote === 51) return 3; // Hi-hat (highest)
    if (midiNote === 38 || midiNote === 40 || midiNote === 37 || midiNote === 50) return 2; // Snare
    if (midiNote === 35 || midiNote === 36 || midiNote === 41 || midiNote === 43 || midiNote === 45) return 1; // Kick (lowest)
    return 0;
}

function midiDrumToFT2Noise(midiNote) {
    if (midiNote === 42 || midiNote === 44 || midiNote === 46 || midiNote === 49 || midiNote === 51) {
        return 14; // High frequency hi-hat/cymbal
    }
    if (midiNote === 38 || midiNote === 40 || midiNote === 37 || midiNote === 50) {
        return 8;  // Mid frequency snare
    }
    if (midiNote === 35 || midiNote === 36 || midiNote === 41 || midiNote === 43 || midiNote === 45) {
        return 1;  // Low frequency kick/tom
    }
    return -1;
}

// Build a sequence of {tick, note, dur} from MIDI events on a given channel
function buildNoteSeq(events, channel) {
    const seq = [];
    const activeNotes = {};
    
    for (const ev of events) {
        if (ev.ch !== channel) continue;
        if (ev.type === 'noteOn') {
            activeNotes[ev.note] = ev.tick;
        } else if (ev.type === 'noteOff') {
            if (activeNotes[ev.note] !== undefined) {
                seq.push({ startTick: activeNotes[ev.note], endTick: ev.tick, note: ev.note });
                delete activeNotes[ev.note];
            }
        }
    }
    
    if (channel === 9) {
        return seq.sort((a, b) => {
            if (a.startTick !== b.startTick) return a.startTick - b.startTick;
            return drumPriority(a.note) - drumPriority(b.note);
        });
    }
    return seq.sort((a, b) => a.startTick - b.startTick);
}

// Convert note sequence to FamiTone2 frame-based events
// NES runs at 60fps (NTSC). tpqn = ticks per quarter note, bpm determines frames per tick.
function seqToFrames(noteSeq, tpqn, bpm, isDrum = false) {
    // frames per tick = (60 fps) / (bpm * tpqn / 60)
    // = 60 * 60 / (bpm * tpqn)
    const framesPerTick = (60.0 * 60.0) / (bpm * tpqn);
    
    // Build a timeline: for each frame, what note is playing?
    // First find total length
    let maxTick = 0;
    for (const n of noteSeq) maxTick = Math.max(maxTick, n.endTick);
    const totalFrames = Math.ceil(maxTick * framesPerTick) + 4;
    
    const frames = new Array(totalFrames).fill(-1); // -1 = rest
    
    for (const n of noteSeq) {
        const startFrame = Math.round(n.startTick * framesPerTick);
        const endFrame = Math.round(n.endTick * framesPerTick);
        const ft2Note = isDrum ? midiDrumToFT2Noise(n.note) : midiNoteToFT2(n.note);
        if (ft2Note < 0) continue;
        for (let f = startFrame; f < endFrame && f < totalFrames; f++) {
            frames[f] = ft2Note;
        }
    }
    return frames;
}

// Encode frames array to FamiTone2 byte stream correctly!
function encodeFramesToFT2(frames) {
    const bytes = [];
    let i = 0;
    while (i < frames.length) {
        const cur = frames[i];
        // Find run length (max 16 frames per duration byte to avoid $fd/$ff collisions)
        let run = 1;
        while (i + run < frames.length && frames[i + run] === cur && run < 16) {
            run++;
        }
        
        // 1. Output note/rest byte (notes are shifted left by 1 for FamiTone2 note format)
        if (cur === -1) {
            bytes.push(0x00); // rest/silence
        } else {
            bytes.push(cur << 1); // Note index * 2
        }
        
        // 2. Output repeat command if note plays for more than 1 frame
        if (run > 1) {
            const r = run - 1;
            // FamiTone2 repeat format: 0x80 | (r << 1) | 1
            bytes.push(0x80 | (r << 1) | 1);
        }
        
        i += run;
    }
    return bytes;
}

// Main conversion
const midiPath = process.argv[2] || 'C:\\Users\\WitmyJ01\\Downloads\\tmnttitl.mid';
const outPath = process.argv[3] || path.join(__dirname, 'lib', 'music.s');
const labelName = process.argv[4] || 'TestMusic3';

const buf = fs.readFileSync(midiPath);
const midi = parseMidi(buf);

console.log(`Converting ${path.basename(midiPath)} to ${labelName}`);
console.log(`MIDI format: ${midi.format}, tracks: ${midi.tracks.length}, TPQN: ${midi.tpqn}`);

// Combine all events from all tracks (for Format 1)
let allEvents = [];
for (const track of midi.tracks) {
    allEvents = allEvents.concat(track.events);
}
allEvents.sort((a, b) => a.tick - b.tick);

// Cap events if the MIDI is extremely large to fit in 32KB NES ROM
if (allEvents.length > 2000) {
    console.log(`Truncating massive MIDI file (has ${allEvents.length} events) to first 2000 events.`);
    allEvents = allEvents.slice(0, 2000);
}

// Find tempo
let tempoEvent = allEvents.find(e => e.type === 'tempo');
let bpm = 120;
if (tempoEvent) {
    bpm = Math.round(60000000 / tempoEvent.uspq);
    console.log(`Original tempo: ${bpm} BPM (${tempoEvent.uspq} us/beat)`);
}

// "Change it a little bit" -- bump tempo up by 12% for a more aggressive feel
// and shift the main melody down one semitone (darker, more menacing)
const modifiedBpm = Math.round(bpm * 1.12);
console.log(`Modified tempo: ${modifiedBpm} BPM`);

// Find what channels have notes
const channels = new Set();
for (const ev of allEvents) {
    if ((ev.type === 'noteOn' || ev.type === 'noteOff') && ev.ch !== undefined) {
        channels.add(ev.ch);
    }
}
console.log(`Active channels: ${[...channels].join(', ')}`);

// Build sequences per channel, pick best 3 channels (melody, bass, harmony)
// Skip channel 9 (MIDI drums) for square/triangle
const channelSeqs = [];
for (const ch of [...channels].sort((a,b)=>a-b)) {
    if (ch === 9) { continue; }
    const seq = buildNoteSeq(allEvents, ch);
    if (seq.length > 5) {
        channelSeqs.push({ ch, seq, noteCount: seq.length });
    }
}
channelSeqs.sort((a,b) => b.noteCount - a.noteCount);
console.log(`Channels with notes: ${channelSeqs.map(c => `ch${c.ch}(${c.noteCount})`).join(', ')}`);

// We'll use up to 3 channels for the 3 square wave channels
// FamiTone2 needs 5 channel streams: ch0(sq1), ch1(sq2), ch2(tri), ch3(noise), ch4(dpcm)
const tpqn = midi.tpqn;

// Helper: modify notes (shift down 1 semitone for darker feel)
function shiftSeq(seq, semitones) {
    return seq.map(n => ({ ...n, note: n.note + semitones }));
}

// Build channel data
const channelData = [];

// Ch0: melody (ch with most notes, shift -1 semitone for darker feel)
if (channelSeqs[0]) {
    const shifted = shiftSeq(channelSeqs[0].seq, -1);
    const frames = seqToFrames(shifted, tpqn, modifiedBpm);
    channelData.push(encodeFramesToFT2(frames));
} else {
    channelData.push([0xBF]); // silence
}

// Ch1: second melody / harmony (second most active channel)
if (channelSeqs[1]) {
    const frames = seqToFrames(channelSeqs[1].seq, tpqn, modifiedBpm);
    channelData.push(encodeFramesToFT2(frames));
} else {
    channelData.push([0xBF]);
}

// Ch2: triangle (bass line, if 3rd channel exists)
if (channelSeqs[2]) {
    const frames = seqToFrames(channelSeqs[2].seq, tpqn, modifiedBpm);
    channelData.push(encodeFramesToFT2(frames));
} else {
    channelData.push([0xBF]);
}

// Ch3: Noise channel (Drums)
if (channels.has(9)) {
    console.log('Extracting drums from Channel 9 (MIDI drums)...');
    const drumSeq = buildNoteSeq(allEvents, 9);
    const frames = seqToFrames(drumSeq, tpqn, modifiedBpm, true);
    channelData.push(encodeFramesToFT2(frames));
} else {
    console.log('No Channel 9 drums found, keeping Noise channel silent.');
    channelData.push([0xBF]);
}

// Ch4: DPCM = silence
channelData.push([0xBF]); // dpcm

// Clamp and ensure all note/special bytes are safe
function clampNotes(bytes) {
    return bytes.map((b, i) => {
        // Keep all special bytes (bit 7 set, $80 to $FF) exactly as-is
        if (b >= 0x80) return b;
        // Keep rest ($00) exactly as-is
        if (b === 0x00) return b;
        // Keep note bytes (note_index << 1) exactly as-is
        return b;
    });
}

// Generate the .s assembly file
// Note: FamiTone2 song header tempo field is actually NTSC frame timer value
// For 144 BPM: framesPerBeat = 60/144*60 = 25 frames. FT2 uses speed*6 frames.
// We'll let the $fb speed command handle tempo and put fixed 307,256 in header.
let asm = ";; Protection Racket - Auto-generated by midi2famitone.js\n" +
          ";; Source: " + path.basename(midiPath) + "\n" +
          ";; Modified: +12% tempo (" + modifiedBpm + " BPM), melody shifted -1 semitone for darker feel.\n\n" +
          labelName + ":\n" +
          "\t.byte 3\n" + // Supports 4 instruments (indexes 0, 1, 2, 3)
          "\t.word @instruments\n" +
          "\t.word @samples-3\n" +
          "\t.word @song0ch0,@song0ch1,@song0ch2,@song0ch3,@song0ch4,307,256\n\n" +
          "@instruments:\n" +
          "\t.byte $70 ;instrument $00 - 25% duty lead\n" +
          "\t.word @env1,@env0,@env0\n" +
          "\t.byte $00\n" +
          "\t.byte $30 ;instrument $01 - 12.5% duty harmony\n" +
          "\t.word @env2,@env0,@env0\n" +
          "\t.byte $00\n" +
          "\t.byte $b0 ;instrument $02 - 50% duty triangle bass\n" +
          "\t.word @env3,@env0,@env0\n" +
          "\t.byte $00\n" +
          "\t.byte $30 ;instrument $03 - 12.5% duty noise drum\n" +
          "\t.word @env4,@env0,@env0\n" +
          "\t.byte $00\n\n" +
          "@samples:\n" +
          "@env0:\n" +
          "\t.byte $c0,$00,$00\n" +
          "@env1:\n" +
          "\t.byte $cf,$cc,$ca,$c8,$c7,$c6,$c5,$c4,$c3,$c2,$c1,$c0,$00,$08\n" +
          "@env2:\n" +
          "\t.byte $c8,$ca,$c9,$c8,$c7,$c6,$c5,$c4,$c3,$c2,$c1,$c0,$00,$08\n" +
          "@env3:\n" +
          "\t.byte $cf,$00,$00\n" + // Triangle Bass sustain envelope
          "@env4:\n" +
          "\t.byte $cf,$c8,$c4,$c2,$c0,$00,$04\n\n";

// Write each channel
const chanLabels = ['song0ch0', 'song0ch1', 'song0ch2', 'song0ch3', 'song0ch4'];
for (let c = 0; c < 5; c++) {
    const label = chanLabels[c];
    const data = clampNotes(channelData[c]);
    
    asm += '@' + label + ':\n';
    
    // Select instrument at the very start of the track!
    if (c === 0) asm += `\t.byte $80\n`; // Instrument 0 (Square 1)
    if (c === 1) asm += `\t.byte $82\n`; // Instrument 1 (Square 2)
    if (c === 2) asm += `\t.byte $84\n`; // Instrument 2 (Triangle)
    if (c === 3 && channels.has(9)) asm += `\t.byte $86\n`; // Instrument 3 (Noise Drums)
    
    asm += '@' + label + 'loop:\n';
    
    // FamiTone2 needs a speed command at start of song0ch0
    if (c === 0) {
        asm += `\t.byte $fb,$06\n`; // speed = 6 frames per tick (approx)
    }
    
    // Write bytes in rows of 16
    const rows = [];
    for (let i = 0; i < data.length; i += 16) {
        const chunk = data.slice(i, i + 16);
        rows.push('\t.byte ' + chunk.map(b => '$' + b.toString(16).padStart(2,'0').toUpperCase()).join(','));
    }
    
    // If data is just [0xBF], write silence loop
    if (data.length <= 2 && data[0] === 0xBF) {
        asm += `\t.byte $bf\n`;
        asm += `\t.byte $fd\n\t.word @` + label + `loop\n\n`;
    } else {
        asm += rows.join('\n') + '\n';
        // Loop back
        asm += `\t.byte $fd\n`;
        asm += `\t.word @` + label + `loop\n\n`;
    }
}

fs.writeFileSync(outPath, asm);
console.log(`\nWrote ${asm.length} bytes to ${outPath}`);
console.log('Channel data sizes:', channelData.map(d => d.length));
