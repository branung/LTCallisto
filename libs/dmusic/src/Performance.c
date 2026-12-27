// Copyright © 2024. GothicKit Contributors
// SPDX-License-Identifier: MIT-Modern-Variant
#include "_Internal.h"
#include <math.h>
#include <stdlib.h>

#ifndef M_PI
	#define M_PI 3.14159
#endif

enum {
	DmInt_DEFAULT_TEMPO = 100,
	DmInt_DEFAULT_SAMPLE_RATE = 44100,
	DmInt_DEFAULT_SCALE_PATTERN = 0xab5ab5,
};

static void DmPerformance_clearLayers(DmPerformance* slf);

DmResult DmPerformance_create(DmPerformance** slf, uint32_t rate) {
	if (slf == NULL) {
		return DmResult_INVALID_ARGUMENT;
	}

	DmPerformance* new = *slf = Dm_alloc(sizeof *new);
	if (new == NULL) {
		return DmResult_MEMORY_EXHAUSTED;
	}

	new->sample_rate = rate == 0 ? DmInt_DEFAULT_SAMPLE_RATE : rate;
	new->reference_count = 1;
	new->tempo = DmInt_DEFAULT_TEMPO;
	new->chord = *Dm_getDefaultChord();

	new->time_signature.beats_per_measure = 4;
	new->time_signature.beat = 4;
	new->time_signature.grids_per_beat = 2;

	DmSynth_init(&new->synth, new->sample_rate);

	if (mtx_init(&new->lock, mtx_plain) != thrd_success) {
		Dm_free(new);
		return DmResult_MUTEX_ERROR;
	}

	DmResult rv = DmMessageQueue_init(&new->control_queue);
	if (rv != DmResult_SUCCESS) {
		mtx_destroy(&new->lock);
		Dm_free(new);
		return rv;
	}

	rv = DmMessageQueue_init(&new->sequence_queue);
	if (rv != DmResult_SUCCESS) {
		mtx_destroy(&new->lock);
		DmMessageQueue_free(&new->control_queue);
		Dm_free(new);
		return rv;
	}

	return DmResult_SUCCESS;
}

DmPerformance* DmPerformance_retain(DmPerformance* slf) {
	if (slf == NULL) {
		return NULL;
	}

	(void) atomic_fetch_add(&slf->reference_count, 1);
	return slf;
}

void DmPerformance_release(DmPerformance* slf) {
	if (slf == NULL) {
		return;
	}

	size_t refs = atomic_fetch_sub(&slf->reference_count, 1) - 1;
	if (refs > 0) {
		return;
	}

	mtx_destroy(&slf->lock);
	DmPerformance_clearLayers(slf);
	for (uint32_t i = 0; i < DmInt_MAX_LAYERS; ++i) {
		DmMessageQueue_free(&slf->layers[i].queue);
	}
	DmMessageQueue_free(&slf->control_queue);
	DmMessageQueue_free(&slf->sequence_queue);
	DmMessageQueue_free(&slf->motif_queue);
	if (slf->segment != NULL) {
		DmSegment_release(slf->segment);
	}
	DmBand_release(slf->band);
	DmSynth_free(&slf->synth);
	Dm_free(slf);
}

static uint32_t Dm_getBoundaryOffset(DmPerformance* slf, DmTiming timing) {
	uint32_t timing_unit_length = 0;

	switch (timing) {
	case DmTiming_INSTANT:
		return slf->time;
	case DmTiming_GRID:
		timing_unit_length = Dm_getBeatLength(slf->time_signature) / slf->time_signature.grids_per_beat;
		break;
	case DmTiming_BEAT:
		timing_unit_length = Dm_getBeatLength(slf->time_signature);
		break;
	case DmTiming_MEASURE:
		timing_unit_length = Dm_getMeasureLength(slf->time_signature);
		break;
	}

	// The segment is being prepared and has yet to begin.
	if (slf->time < slf->signature_start) {
		return slf->signature_start;
	}

	uint32_t delay = 0;
	uint32_t offset = slf->time - slf->signature_start;

	if (offset != 0) {
		delay = timing_unit_length - (offset % timing_unit_length);
	}

	return slf->time + delay;
}

// Not upstream: a style may have notes ahead of its pattern's first beat.
// DirectMusic prepares what comes a while before it is due, so they play ahead of the beat.
static void DmPerformance_queueSegment(DmPerformance* slf, DmMessage* msg, uint32_t start, DmQueueConflictResolution cr) {
	uint32_t const lead = slf->carry_notes && msg->segment.segment != NULL ? msg->segment.segment->lead : 0;
	uint32_t const time = start > lead ? start - lead : 0;
	msg->segment.start = start;
	DmMessageQueue_add(&slf->control_queue, msg, time > slf->time ? time : slf->time, cr);
}

// The same for a pattern. One that begins too soon after the segment has no time to be prepared.
static uint32_t DmPerformance_getPrepareTime(DmPerformance const* slf, uint32_t start) {
	return start >= slf->lead ? start - slf->lead : start;
}

DmResult DmPerformance_playSegment(DmPerformance* slf, DmSegment* sgt, DmTiming timing) {
	if (slf == NULL) {
		return DmResult_INVALID_ARGUMENT;
	}

	if (sgt != NULL && !sgt->downloaded) {
		Dm_report(DmLogLevel_ERROR, "DmPerformance: You must download the segment before playing it");
		return DmResult_INVALID_ARGUMENT;
	}

	DmMessage msg;
	msg.time = 0;
	msg.type = DmMessage_SEGMENT;
	msg.segment.segment = sgt;
	msg.segment.loop = 0;
	msg.segment.natural = false;

	if (mtx_lock(&slf->lock) != thrd_success) {
		return DmResult_MUTEX_ERROR;
	}

	// Under the lock: the boundary depends on how far another thread has rendered.
	uint32_t offset = Dm_getBoundaryOffset(slf, timing);

	// Not upstream: a request cancels the pending ones that would start at or after it.
	// An earlier one plays until the request takes over, as in DirectMusic.
	(void) DmMessageQueue_cancelRequests(&slf->control_queue, offset);
	DmPerformance_queueSegment(slf, &msg, offset, DmQueueConflict_REPLACE);

	(void) mtx_unlock(&slf->lock);
	return DmResult_SUCCESS;
}

void DmPerformance_setSegmentEndCallback(DmPerformance* slf, DmSegmentEndCallback* callback, void* ctx) {
	if (slf == NULL || mtx_lock(&slf->lock) != thrd_success) {
		return;
	}

	slf->end_callback = callback;
	slf->end_context = ctx;
	(void) mtx_unlock(&slf->lock);
}

void DmPerformance_setCarryNotes(DmPerformance* slf, bool carry) {
	if (slf == NULL || mtx_lock(&slf->lock) != thrd_success) {
		return;
	}

	slf->carry_notes = carry;
	(void) mtx_unlock(&slf->lock);
}

void DmPerformance_setChannelCount(DmPerformance* slf, uint32_t count) {
	if (slf == NULL || mtx_lock(&slf->lock) != thrd_success) {
		return;
	}

	slf->synth.channel_limit = count;
	(void) mtx_unlock(&slf->lock);
}

static uint8_t bit_count(uint32_t v) {
	uint8_t count = 0;

	for (uint8_t i = 0u; i < 32; ++i) {
		count += v & 1;
		v >>= 1;
	}

	return count;
}

static uint32_t fixup_scale(uint32_t scale, uint8_t scale_root) {
	uint32_t const FALLBACK_SCALES[12] = {
	    0xab5ab5,
	    0x6ad6ad,
	    0x5ab5ab,
	    0xad5ad5,
	    0x6b56b5,
	    0x5ad5ad,
	    0x56b56b,
	    0xd5ad5a,
	    0xb56b56,
	    0xd6ad6a,
	    0xb5ab5a,
	    0xad6ad6,
	};

	// Force the scale to be exactly two octaves wide by zero-ing out the upper octave and
	// copying the lower octave into the upper one
	scale = (scale & 0x0FFF) | (scale << 12);

	// Add the root to the scale
	scale = scale >> (12 - (scale_root & 12));

	// Clean up the scale again.
	scale = (scale & 0x0FFF) | (scale << 12);

	// If there are less than 5 bits set in the scale, figure out a fallback to use instead
	if (bit_count(scale & 0xFFF) <= 4) {
		uint32_t best_scale = FALLBACK_SCALES[0];
		uint32_t best_score = 0;

		for (size_t i = 0; i < 12; ++i) {
			// Determine the score by checking the number of bits which are set in both
			uint32_t score = bit_count((FALLBACK_SCALES[i] & scale) & 0xFFF);

			if (score > best_score) {
				best_scale = FALLBACK_SCALES[i];
				best_score = score;
			}
		}

		scale = best_scale;
	}

	// Copy the second octave of the scale to the third, but only if the third octave is empty
	if (!(scale & 0xFF000000)) {
		scale |= (scale & 0xFFF000) << 12;
	}

	return scale;
}

static int DmPerformance_musicValueToMidi(struct DmSubChord chord, DmPlayModeFlags mode, uint16_t value) {
	uint32_t offset = 0;

	// Make sure the octave is not negative. If it is, transpose it up, and save the note offset.
	// TODO: Not sure what this actually does
	while (value >= 0xE000) {
		value += 0x1000;
		offset -= 12;
	}

	// Make sure that we can add 7 to the scale offset without overflowing. If we cannot, trim off the excess
	// bytes and move the note offset one octave lower
	uint16_t music_tmp = (value & 0x00F0) + 0x0070;
	if (music_tmp & 0x0F00) {
		value = (value & 0xFF0F) | (music_tmp & 0x00F0);
		offset -= 12;
	}

	// Determine the root of the note
	uint16_t root = 0;

	if (mode & DmPlayMode_CHORD_ROOT) {
		root = chord.chord_root;
	} else if (mode & DmPlayMode_KEY_ROOT) {
		Dm_report(DmLogLevel_DEBUG, "DmPerformance: DmPlayMode_KEY_ROOT requested but we don't support it");
		return -1;
	}

	// Now, to the meat of the routine: Determine the actual note position based on the chord and scale patterns!
	if (!(mode & (DmPlayMode_CHORD_INTERVALS | DmPlayMode_SCALE_INTERVALS))) {
		Dm_report(DmLogLevel_DEBUG,
		          "DmPerformance: Neither DmPlayMode_CHORD_INTERVALS, nor DmPlayMode_SCALE_INTERVALS requested");
		return -1;
	}

	// Make sure we actually have a scale to play from and fix it up (?)
	// TODO: Why do we need to fixup the scale?
	uint32_t scale_pattern = chord.scale_pattern ? chord.scale_pattern : DmInt_DEFAULT_SCALE_PATTERN;
	scale_pattern = fixup_scale(scale_pattern, chord.scale_root);

	uint32_t chord_pattern = chord.chord_pattern;
	if (chord_pattern == 0) {
		chord_pattern = 1;
	}

	uint16_t chord_position = (value & 0x0f00) >> 8;
	uint16_t scale_position = (value & 0x0070) >> 4; // Make sure scale position < 8

	int16_t note_accidentals = value & 0x000f;
	if (note_accidentals > 8) {
		note_accidentals -= 16;
	}

	int note_value = 0;
	int note_offset = 0;
	uint32_t note_pattern = 0;
	uint16_t note_position = 0;

	uint16_t root_octave = root % 12;
	uint16_t chord_bits = bit_count(chord_pattern);

	if ((mode & DmPlayMode_CHORD_INTERVALS) && scale_position == 0 && (chord_position < chord_bits)) {
		note_offset = root + note_accidentals;
		note_pattern = chord_pattern;
		note_position = chord_position;
	} else if ((mode & DmPlayMode_CHORD_INTERVALS) && (chord_position < chord_bits)) {
		note_pattern = chord_pattern;
		note_position = chord_position;

		// Skip to the first note in the chord
		if (note_pattern != 0) {
			while ((note_pattern & 1) == 0) {
				note_pattern >>= 1;
				note_value += 1;
			}
		}

		if (note_position > 0) {
			do {
				note_pattern >>= 1;
				note_value += 1;

				if (note_pattern & 1) {
					note_position -= 1;
				}

				if (note_pattern == 0) {
					note_value += note_position;
					break;
				}
			} while (note_position > 0);
		}

		note_value += root_octave;
		note_offset = note_accidentals + root - root_octave;

		note_pattern = scale_pattern >> (note_value % 12);
		note_position = scale_position;
	} else if (mode & DmPlayMode_SCALE_INTERVALS) {
		note_value = root_octave;
		note_offset = note_accidentals + root - root_octave;

		note_pattern = scale_pattern >> root_octave;
		note_position = chord_position * 2 + scale_position;
	} else {
		return -1;
	}

	note_position += 1; // the actual position of the note (1-indexed)
	for (; note_position > 0; note_pattern >>= 1) {
		note_value += 1;

		if (note_pattern & 1) {
			note_position -= 1;
		}

		if (note_pattern == 0) {
			note_value += note_position;
			break;
		}
	}

	note_value -= 1; // The loop counts one too many semitones (?)
	note_value = note_value + note_offset;

	// Take the note down an octave it the root is < 12
	note_value += offset;
	if (mode & DmPlayMode_CHORD_ROOT) {
		note_value = ((short) ((value >> 12) & 0xF) * 12) + note_value - 12;
	} else {
		note_value = ((short) ((value >> 12) & 0xF) * 12) + note_value;
	}

	return note_value;
}

#define DmInt_CURVE_SPACING 5

// Where a pattern's notes and curves come from and go to.
typedef struct DmPatternPlace {
	DmSegment* segment;
	uint32_t group;

	/// \brief The pattern's start, and the same moment in the segment's own time.
	uint32_t time;
	uint32_t segment_time;

	/// \brief What stands on the grid from here on is not played.
	uint32_t end;
	DmMessageQueue* out;
} DmPatternPlace;

// Not upstream: a chord and a mute count from their own time on, for each note by where it stands on the grid
static uint32_t DmPatternPlace_getGridTime(DmPatternPlace const* slf, uint32_t grid, DmTimeSignature sig) {
	return slf->segment_time + (uint32_t) Dm_getTimeOffset(grid, 0, sig);
}

static struct DmSubChord DmPatternPlace_getSubChord(DmPatternPlace const* slf, uint32_t time, uint8_t level) {
	DmMessage_Chord const* chord = DmSegment_getChord(slf->segment, slf->group, time);
	for (size_t i = 0; i < chord->subchord_count; ++i) {
		if (chord->subchords[i].levels & (1u << level)) {
			return chord->subchords[i];
		}
	}

	// By default, we just use the first one.
	return chord->subchords[0];
}

static DmResult DmPattern_generateNoteMessages(DmPart* part,
                                               DmPartReference* pref,
                                               DmPatternPlace const* place,
                                               uint32_t variation) {
	uint32_t const time = place->time;
	DmMessageQueue* out = place->out;

	// Now we are ready to create all the note on/note off messages
	// for this pattern
	for (size_t j = 0; j < part->note_count; ++j) {
		DmNote note = part->notes[j];

		// We ignore notes which do not correspond to the selected variation
		if (!(note.variation & variation)) {
			continue;
		}

		uint32_t const grid_time = DmPatternPlace_getGridTime(place, note.grid_start, part->time_signature);
		uint32_t const channel =
		    DmSegment_getChannel(place->segment, place->group, pref->logical_part_id, grid_time);
		if (channel == DmInt_CHANNEL_MUTED || grid_time - place->segment_time + time >= place->end) {
			continue;
		}

		DmPlayModeFlags flags = note.play_mode_flags == DmPlayMode_NONE ? part->play_mode_flags : note.play_mode_flags;

		int midi = note.music_value;
		if (flags != DmPlayMode_FIXED) {
			struct DmSubChord chord = DmPatternPlace_getSubChord(place, grid_time, pref->subchord_level);
			midi = DmPerformance_musicValueToMidi(chord, flags, note.music_value);
		}

		if (midi < 0) {
			// We were unable to convert the music value
			Dm_report(DmLogLevel_WARN, "DmPerformance: Unable to convert music value %d to MIDI", note.music_value);
			continue;
		}

		int32_t offset = Dm_getTimeOffset(note.grid_start, note.time_offset, part->time_signature);

		if (note.time_range != 0) {
			offset += Dm_randRange(note.time_range);
		}

		// Not upstream: the duration and velocity ranges vary the duration and the velocity, not the offset
		uint32_t duration = note.duration;
		if (note.duration_range != 0) {
			duration = (uint32_t) max_s32((int32_t) duration + Dm_randRange((int32_t) note.duration_range), 1);
		}

		uint32_t velocity = note.velocity;
		if (note.velocity_range != 0) {
			velocity = (uint32_t) clamp_s32((int32_t) velocity + Dm_randRange(note.velocity_range), 1, 127);
		}

		// A note pushed ahead of the segment's start plays at the start (see Dm_getTimeOffset)
		int64_t at = (int64_t) time + offset;
		if (at < 0) {
			at = 0;
		}

		DmMessage msg;
		msg.type = DmMessage_NOTE;
		msg.time = 0;

		msg.note.on = true;
		msg.note.note = (uint8_t) midi;
		msg.note.velocity = (uint8_t) velocity;
		msg.note.channel = channel;
		msg.note.origin = grid_time - place->segment_time + time;

		DmResult rv = DmMessageQueue_add(out, &msg, (uint32_t) at, DmQueueConflict_APPEND);
		if (rv != DmResult_SUCCESS) {
			return rv;
		}

		msg.note.on = false;
		msg.note.note = (uint8_t) midi;

		rv = DmMessageQueue_add(out, &msg, (uint32_t) (at + duration), DmQueueConflict_APPEND);
		if (rv != DmResult_SUCCESS) {
			return rv;
		}
	}

	return DmResult_SUCCESS;
}

static float DmCurve_lerp(DmCurve* curve, float phase) {
	switch (curve->curve_shape) {
	case DmCurveShape_LINEAR:
		return lerp(phase, curve->start_value, curve->end_value);
	case DmCurveShape_INSTANT:
		return curve->end_value;
	case DmCurveShape_EXP:
		return lerp(powf(phase, 4), curve->start_value, curve->end_value);
	case DmCurveShape_LOG:
		return lerp(sqrtf(phase), curve->start_value, curve->end_value);
	case DmCurveShape_SINE: {
		phase = (sinf((phase - 0.5f) * (float) M_PI) + 1) * 0.5f;
		return lerp(phase, curve->start_value, curve->end_value);
	}
	}

	return curve->start_value;
}

static DmResult
DmPattern_generateControlChangeCurve(DmCurve* curve, uint32_t time, uint32_t channel, DmMessageQueue* out) {
	// Some MIDI control curves have invalid ranges (e.g. -22000 to 127)
	// Not upstream: an instant curve only has its end value, and its start may be anything
	bool start_in_range = (curve->start_value >= 0 && curve->start_value <= 127) ||
	    curve->curve_shape == DmCurveShape_INSTANT;
	bool end_in_range = curve->end_value >= 0 && curve->end_value <= 127;
	if (!(start_in_range && end_in_range)) {
		Dm_report(DmLogLevel_DEBUG, "DmPerformance: Curve is out-of-range");
		return DmResult_SUCCESS;
	}

	// Not upstream: one step more than the spacing gives, on the end value.
	// A curve shorter than the spacing still sends it, because an instant change is written as one tick long.
	uint32_t const steps = curve->curve_shape == DmCurveShape_INSTANT ? 0 : curve->duration / DmInt_CURVE_SPACING;
	float prev = -1;
	for (uint32_t k = 0; k <= steps; ++k) {
		uint32_t offset = k < steps ? k * DmInt_CURVE_SPACING : (steps == 0 ? 0 : curve->duration);
		float phase = (float) offset / (float) curve->duration;
		float value = k < steps ? DmCurve_lerp(curve, phase) : curve->end_value;

		DmMessage msg;
		msg.time = 0;

		msg.type = DmMessage_CONTROL;
		msg.control.control = curve->cc_data;
		msg.control.channel = channel;
		msg.control.value = value / 127.f;
		msg.control.reset = curve->flags & DmCurveFlags_RESET;
		msg.control.reset_value = curve->reset_value / 127.f;

		// Optimization: Don't emit a message if the value is the same as the previous one.
		if (msg.control.value == prev) {
			continue;
		}

		DmResult rv = DmMessageQueue_add(out, &msg, time + offset, DmQueueConflict_APPEND);
		if (rv != DmResult_SUCCESS) {
			return rv;
		}

		prev = msg.control.value;
	}

	return DmResult_SUCCESS;
}

static DmResult DmPattern_generatePitchBendCurve(DmCurve* curve, uint32_t time, uint32_t channel, DmMessageQueue* out) {
	uint32_t const steps = curve->curve_shape == DmCurveShape_INSTANT ? 0 : curve->duration / DmInt_CURVE_SPACING;
	int prev = INT32_MIN; // Not upstream: the start value is sent too, as is the end value (see above)
	for (uint32_t k = 0; k <= steps; ++k) {
		uint32_t offset = k < steps ? k * DmInt_CURVE_SPACING : (steps == 0 ? 0 : curve->duration);
		float phase = (float) offset / (float) curve->duration;
		float value = k < steps ? DmCurve_lerp(curve, phase) : curve->end_value;

		DmMessage msg;
		msg.time = 0;

		msg.type = DmMessage_PITCH_BEND;
		msg.pitch_bend.value = (int) value;
		msg.pitch_bend.channel = channel;
		msg.pitch_bend.reset = curve->flags & DmCurveFlags_RESET;
		msg.pitch_bend.reset_value = (int) value;

		// Optimization: Don't emit a message if the value is the same as the previous one.
		if (msg.pitch_bend.value == prev) {
			continue;
		}

		DmResult rv = DmMessageQueue_add(out, &msg, time + offset, DmQueueConflict_APPEND);
		if (rv != DmResult_SUCCESS) {
			return rv;
		}

		prev = msg.pitch_bend.value;
	}

	return DmResult_SUCCESS;
}

// The messages of one curve of a sequence track. Unlike the two above, which serve a style's patterns, it always ends
// on the curve's end value, because such a curve is often one tick long, a plain controller change.
DmResult DmCurve_generateSequence(DmCurve* curve, uint32_t time, uint32_t channel, DmSequenceList* out) {
	uint32_t const sounds = DmCurve_getSequenceTime(time, curve->time_offset);
	DmMessage msg;
	memset(&msg, 0, sizeof msg);

	if (curve->event_type == DmCurveType_CONTROL_CHANGE) {
		msg.type = DmMessage_CONTROL;
		msg.control.control = curve->cc_data;
		msg.control.channel = channel;
	} else if (curve->event_type == DmCurveType_PITCH_BEND) {
		msg.type = DmMessage_PITCH_BEND;
		msg.pitch_bend.channel = channel;
	} else {
		Dm_report(DmLogLevel_DEBUG, "DmSegment: Sequence curve type %d not implemented", curve->event_type);
		return DmResult_SUCCESS;
	}

	uint32_t duration = (int32_t) curve->duration > 0 ? curve->duration : 0;
	if (curve->curve_shape == DmCurveShape_INSTANT) {
		duration = 0;
	}

	int32_t prev = INT32_MIN;
	for (uint32_t offset = 0;; offset += DmInt_CURVE_SPACING) {
		bool const last = offset >= duration;
		if (last) {
			offset = duration;
		}

		int32_t value = last ? curve->end_value : (int32_t) DmCurve_lerp(curve, (float) offset / (float) duration);
		if (value != prev) {
			prev = value;
			msg.time = sounds + offset;

			if (msg.type == DmMessage_CONTROL) {
				msg.control.value = (float) clamp_s32(value, 0, 127) / 127.f;
			} else {
				msg.pitch_bend.value = clamp_s32(value, 0, 16383);
			}

			DmSequenceItem item;
			item.origin = time;
			item.message = msg;

			DmResult rv = DmSequenceList_add(out, item);
			if (rv != DmResult_SUCCESS) {
				return rv;
			}
		}

		if (last) {
			return DmResult_SUCCESS;
		}
	}
}

static DmResult DmPattern_generateCurveMessages(DmPart* part,
                                                DmPartReference* pref,
                                                DmPatternPlace const* place,
                                                uint32_t variation) {
	uint32_t const time = place->time;
	DmMessageQueue* out = place->out;

	for (size_t j = 0; j < part->curve_count; ++j) {
		DmCurve curve = part->curves[j];

		// Not upstream: mtDuration is a signed MUSIC_TIME read into a uint32_t, so a negative duration would
		// ask the curve generators below for billions of steps. A curve with no extent has nothing to send.
		if ((int32_t) curve.duration <= 0) {
			Dm_report(DmLogLevel_DEBUG,
			          "DmPerformance: Curve has non-positive duration (%d); skipping",
			          (int) (int32_t) curve.duration);
			continue;
		}

		// We ignore notes which do not correspond to the selected variation
		if (!(curve.variation & variation)) {
			continue;
		}

		uint32_t const grid_time = DmPatternPlace_getGridTime(place, curve.grid_start, part->time_signature);
		uint32_t const channel =
		    DmSegment_getChannel(place->segment, place->group, pref->logical_part_id, grid_time);
		if (channel == DmInt_CHANNEL_MUTED) {
			continue;
		}

		// Not upstream: signed, and clamped at the segment start, as the notes above are
		int64_t at = (int64_t) time + Dm_getTimeOffset(curve.grid_start, curve.time_offset, part->time_signature);
		if (at < 0) {
			at = 0;
		}
		uint32_t start = (uint32_t) at;

		DmResult rv = DmResult_SUCCESS;
		switch (curve.event_type) {
		case DmCurveType_PITCH_BEND:
			rv = DmPattern_generatePitchBendCurve(&curve, start, channel, out);
			break;
		case DmCurveType_CONTROL_CHANGE:
			rv = DmPattern_generateControlChangeCurve(&curve, start, channel, out);
			break;
		case DmCurveType_MONO_AFTERTOUCH:
		case DmCurveType_POLY_AFTERTOUCH:
			// NOTE(lmichaelis): This is MIDI CC 2 (Breath Controller) and MIDI CC 4 (Foot Pedal). Neither are
			//                   implemented in TSF and only CC 2 is implemented in FluidSynth with some caveats.
			Dm_report(DmLogLevel_WARN,
			          "DmPerformance: Curve type %d not implemented (midi channel pressure)",
			          curve.event_type);
			break;
		}

		if (rv != DmResult_SUCCESS) {
			return rv;
		}
	}

	return DmResult_SUCCESS;
}

static DmResult
DmPattern_generateMessages(DmPattern* slf, DmStyle* sty, DmPatternPlace const* place, uint32_t plays) {
	int8_t locked[UINT8_MAX + 1];
	memset(locked, -1, sizeof locked);

	// 1. Select the variation IDs for each part
	for (size_t i = 0; i < slf->parts.length; ++i) {
		DmPartReference* pref = &slf->parts.data[i];
		DmPart* part = DmStyle_findPart(sty, pref);

		if (part == NULL) {
			Dm_report(DmLogLevel_WARN, "DmPerformance: Part reference could not be resolved!");
			continue;
		}

		// Not upstream: a part with no variation to play has no notes to divide by
		uint32_t const valid = DmPart_getValidVariations(part);
		if (valid == 0) {
			continue;
		}

		// Parts with the same lock play the same variation, as far as each has it. One that does not picks its own,
		// and the parts after it follow that one.
		int8_t* lock = pref->variation_lock_id != 0 ? &locked[pref->variation_lock_id] : NULL;
		uint32_t variation = 0;
		if (lock != NULL && *lock >= 0 && ((valid >> *lock) & 1)) {
			variation = (uint32_t) *lock;
		} else {
			// TODO: DmVariation_RANDOM_START should start anywhere, and DmVariation_NO_REPEAT remember the last one.
			bool const random =
			    pref->random_variation != DmVariation_SEQUENTIAL && pref->random_variation != DmVariation_RANDOM_START;
			variation = DmPart_pickVariation(valid, random ? Dm_rand() : plays);
		}

		if (lock != NULL) {
			*lock = (int8_t) variation;
		}

		// Now we can create the actual messages for the pattern.
		DmResult rv = DmPattern_generateNoteMessages(part, pref, place, 1u << variation);
		if (rv != DmResult_SUCCESS) {
			return rv;
		}

		rv = DmPattern_generateCurveMessages(part, pref, place, 1u << variation);
		if (rv != DmResult_SUCCESS) {
			return rv;
		}
	}

	return DmResult_SUCCESS;
}

static DmResult DmPerformance_playPattern(DmPerformance* slf, DmLayer* layer, DmPattern* pttn, uint32_t time) {
	DmTimeSignature const signature = layer->style->time_signature;
	uint32_t const layer_index = (uint32_t) (layer - slf->layers);

	Dm_report(DmLogLevel_INFO,
	          "DmPerformance: Playing pattern '%s' (layer %d, measure %d, length %d)",
	          pttn->info.unam,
	          layer_index,
	          time / Dm_getMeasureLength(signature) + 1,
	          pttn->length_measures);

	// Stop any already playing pattern.
	if (slf->carry_notes || slf->layer_count > 1) {
		// DirectMusic has already given these notes their times, and a new pattern does not change them.
		(void) DmMessageQueue_takeNotes(&slf->sequence_queue, &layer->queue, time, 0, false);
	} else {
		DmMessageQueue_clear(&layer->queue);
		DmSynth_sendNoteOffEverything(&slf->synth);
		DmSynth_reset(&slf->synth);
	}

	// Generate the new pattern's messages
	DmPatternPlace place;
	place.segment = slf->segment;
	place.group = layer->group;
	place.time = time;
	place.segment_time = time - slf->segment_start + slf->segment_offset;
	place.end = slf->carry_notes && slf->segment != NULL ? slf->segment_start + slf->segment->length : UINT32_MAX;
	place.out = &layer->queue;

	uint32_t* plays = layer->plays != NULL ? &layer->plays[pttn - layer->style->patterns.data] : NULL;
	DmResult rv = DmPattern_generateMessages(pttn, layer->style, &place, plays != NULL ? (*plays)++ : 0);
	if (rv != DmResult_SUCCESS) {
		return rv;
	}

	// Schedule a new pattern to be played after this one if one is not already scheduled
	DmMessage msg;
	memset(&msg, 0, sizeof msg);
	msg.type = DmMessage_COMMAND;
	msg.command.group = layer->group;
	msg.command.layer = layer_index;
	msg.command.command = DmCommand_GROOVE;
	msg.command.groove_level = layer->groove;
	msg.command.groove_range = layer->groove_range;
	msg.command.repeat_mode = DmPatternSelect_RANDOM;

	msg.command.start = time + Dm_getMeasureLength(signature) * pttn->length_measures;

	// Will keep any existing command message and discard the new one.
	return DmMessageQueue_add(
	    &layer->queue, &msg, DmPerformance_getPrepareTime(slf, msg.command.start), DmQueueConflict_KEEP);
}

static void DmPerformance_handleCommandMessage(DmPerformance* slf, DmMessage_Command* msg) {
	DmLayer* layer = &slf->layers[msg->layer];

	// Nothing begins at the segment's end but the next one. This one is being prepared ahead of it.
	if (slf->carry_notes && slf->segment != NULL && msg->start >= slf->segment_start + slf->segment->length) {
		return;
	}

	if (msg->command == DmCommand_GROOVE) {
		layer->groove = msg->groove_level;
		layer->groove_range = msg->groove_range;
	} else if (msg->command == DmCommand_END_AND_INTRO) {
		Dm_report(DmLogLevel_WARN, "DmPerformance: Command message with command %d not implemented", msg->command);
	}

	// Randomize the groove level
	uint32_t groove = layer->groove;
	if (layer->groove_range != 0) {
		groove = (uint32_t) clamp_s32((int32_t) groove + Dm_randRange(layer->groove_range), 1, 100);
	}

	// Not upstream: a layer may have no style if its file is missing, and DmStyle_getRandomPattern does not check
	if (layer->style == NULL || layer->style->patterns.length == 0) {
		Dm_report(DmLogLevel_INFO, "DmPerformance: Command before any style. Silence ensues ...");
		return;
	}

	DmPattern* pttn = DmStyle_getRandomPattern(layer->style, groove, msg->command);
	if (pttn == NULL) {
		Dm_report(DmLogLevel_INFO, "DmPerformance: No suitable pattern found. Silence ensues ...", msg->command);
		return;
	}

	(void) DmPerformance_playPattern(slf, layer, pttn, msg->start);
}

static void DmPerformance_handleStyleMessage(DmPerformance* slf, DmMessage_Style* msg) {
	DmLayer* layer = &slf->layers[msg->layer];

	DmStyle_release(layer->style);
	Dm_free(layer->plays);
	layer->style = DmStyle_retain(msg->style);

	// An allocation failure leaves the counts out: a sequence of variations then stays on its first.
	size_t const size = sizeof(uint32_t) * (layer->style->patterns.length + 1);
	layer->plays = Dm_alloc(size);
	if (layer->plays != NULL) {
		memset(layer->plays, 0, size);
	}

	// The first layer's signature is the one segments start on.
	if (msg->layer == 0) {
		slf->time_signature = layer->style->time_signature;
		slf->signature_start = msg->start;
	}

	// The style's own pattern starts here, unless a command of the segment's comes at the same time.
	DmMessage cmd;
	memset(&cmd, 0, sizeof cmd);
	cmd.type = DmMessage_COMMAND;
	cmd.command.layer = msg->layer;
	cmd.command.command = DmCommand_GROOVE;
	cmd.command.groove_level = layer->groove;
	cmd.command.groove_range = layer->groove_range;
	cmd.command.start = msg->start;
	(void) DmMessageQueue_add(&slf->control_queue, &cmd, msg->time, DmQueueConflict_KEEP);
}

// The first style of a layer is there from the start, whenever its track has it come in
static uint32_t DmPerformance_getStyleTime(DmSegment const* sgt, DmMessage_Style const* msg, uint32_t start) {
	for (size_t i = 0; i < sgt->messages.length; ++i) {
		DmMessage const* m = &sgt->messages.data[i];
		if (m->type == DmMessage_STYLE && m->style.layer == msg->layer && m->time < msg->time) {
			return msg->time;
		}
	}

	return start;
}

// Not upstream: a segment may have several style tracks, and DirectMusic plays a pattern of each at once.
// The command, chord and mute tracks say by their groups which of them they are for.
static void DmPerformance_clearLayers(DmPerformance* slf) {
	for (uint32_t i = 0; i < DmInt_MAX_LAYERS; ++i) {
		DmLayer* layer = &slf->layers[i];
		DmMessageQueue_clear(&layer->queue);
		DmStyle_release(layer->style);
		Dm_free(layer->plays);

		layer->style = NULL;
		layer->plays = NULL;
		layer->group = 0;
		layer->groove = 1;
		layer->groove_range = 0;
	}

	slf->layer_count = 0;
}

static void DmPerformance_setLayers(DmPerformance* slf, DmSegment const* sgt) {
	for (size_t i = 0; i < sgt->messages.length; ++i) {
		DmMessage const* msg = &sgt->messages.data[i];
		if (msg->type != DmMessage_STYLE || msg->style.layer >= DmInt_MAX_LAYERS) {
			continue;
		}

		slf->layers[msg->style.layer].group = msg->style.group;
		if (msg->style.layer >= slf->layer_count) {
			slf->layer_count = msg->style.layer + 1;
		}
	}
}

// A layer follows the first command track that shares a group with it.
static void DmPerformance_queueCommand(DmPerformance* slf, DmSegment* sgt, DmMessage* msg, uint32_t start) {
	for (uint32_t i = 0; i < slf->layer_count; ++i) {
		uint32_t const group = slf->layers[i].group;
		uint32_t track = 0;
		for (size_t j = 0; j < sgt->messages.length && track == 0; ++j) {
			DmMessage const* m = &sgt->messages.data[j];
			if (m->type == DmMessage_COMMAND && (m->command.group & group)) {
				track = m->command.group;
			}
		}

		if (track != 0 && msg->command.group == track) {
			msg->command.layer = i;
			msg->command.start = start;
			DmMessageQueue_add(
			    &slf->control_queue, msg, DmPerformance_getPrepareTime(slf, start), DmQueueConflict_REPLACE);
		}
	}
}

static void DmPerformance_handleSegmentMessage(DmPerformance* slf, DmMessage_SegmentChange* msg) {
	DmSegment* sgt = msg->segment;

	// Get rid of the currently playing segment. The message holds a reference to the new one.
	if (slf->segment != NULL) {
		DmSegment_release(slf->segment);
		slf->segment = NULL;
	}

	// Not upstream: a requested segment that has yet to start stays requested. The clock restarts here.
	DmMessageList requests;
	DmMessageList_init(&requests);
	if (sgt != NULL) {
		(void) DmMessageQueue_takeRequests(&slf->control_queue, &requests, slf->time);
	}

	DmMessageQueue_clear(&slf->control_queue);

	// How long until the new one begins
	uint32_t const begin = msg->start > slf->time ? msg->start - slf->time : 0;
	if (slf->carry_notes && (msg->natural || begin != 0)) {
		bool const cut = !msg->natural;
		(void) DmMessageQueue_takeNotes(&slf->sequence_queue, &slf->sequence_queue, msg->start, slf->time, cut);
		for (uint32_t i = 0; i < slf->layer_count; ++i) {
			(void) DmMessageQueue_takeNotes(
			    &slf->sequence_queue, &slf->layers[i].queue, msg->start, slf->time, cut);
		}
	} else {
		DmMessageQueue_clear(&slf->sequence_queue);
		DmSynth_sendNoteOffEverything(&slf->synth);
	}

	// Motifs play on, unless all is to stop.
	if (sgt != NULL || msg->natural) {
		(void) DmMessageQueue_takeNotes(&slf->motif_queue, &slf->motif_queue, UINT32_MAX, slf->time, false);
	} else {
		DmMessageQueue_clear(&slf->motif_queue);
	}

	DmPerformance_clearLayers(slf);
	slf->signature_start = begin;

	// If a `NULL`-segment is provided, simply stop the playing segment!
	if (sgt == NULL) {
		DmBand_release(slf->band);

		slf->time = 0;
		slf->segment = NULL;
		slf->band = NULL;
		DmMessageList_free(&requests);
		return;
	}

	Dm_report(DmLogLevel_INFO,
	          "DmPerformance: Playing segment \"%s\" (repeat %d/%d)",
	          msg->segment->info.unam,
	          msg->loop + 1,
	          msg->segment->repeats);

	// Reset the time to combat drift
	slf->time = 0;

	// Import all the new segment's messages
	// NOTE: If we have a different `play_start` or `loop_start`, we need to discard messages
	//       before it and make sure to re-align them at time 0.
	uint32_t start = msg->loop != 0 ? sgt->loop_start : sgt->play_start;
	uint32_t end = (msg->loop != 0 && sgt->loop_end != 0) ? sgt->loop_end : sgt->length;

	DmPerformance_setLayers(slf, sgt);
	slf->lead = slf->carry_notes ? sgt->lead : 0;

	// Not upstream: a segment that names no chord plays in the default one, not in the one before it
	slf->chord = *Dm_getDefaultChord();

	for (size_t i = 0; i < sgt->sequence.length; ++i) {
		// A note's note off has its note's origin, so it comes along wherever it falls.
		DmSequenceItem* item = &sgt->sequence.data[i];
		if (item->origin < start || item->origin >= end) {
			continue;
		}

		uint32_t const time = item->message.time > start ? item->message.time - start : 0;
		DmMessage note = item->message;
		if (note.type == DmMessage_NOTE) {
			note.note.origin = begin + item->origin - start;
		}

		DmMessageQueue_add(&slf->sequence_queue, &note, begin + time, DmQueueConflict_APPEND);
	}

	for (size_t i = 0; i < sgt->messages.length; ++i) {
		DmMessage* m = &sgt->messages.data[i];

		// Messages that begin at time -1 should be scheduled at the start of the performance
		if (m->time == 0xffffffff) {
			m->time = start;
		}

		uint32_t const at = m->type == DmMessage_STYLE ? DmPerformance_getStyleTime(sgt, &m->style, start) : m->time;

		// Messages occur before the indicated start offset or after the end offset are cut out.
		if (at < start || at > end) {
			continue;
		}

		// The message starts at the indicated message's time but aligned at zero based on the start offset.
		uint32_t mt = begin + at - start;

		if (m->type == DmMessage_COMMAND) {
			DmPerformance_queueCommand(slf, sgt, m, mt);
		} else if (m->type == DmMessage_STYLE) {
			if (m->style.layer < DmInt_MAX_LAYERS && m->style.style != NULL) {
				m->style.start = mt;
				DmMessageQueue_add(
				    &slf->control_queue, m, DmPerformance_getPrepareTime(slf, mt), DmQueueConflict_REPLACE);
			}
		} else if (m->type != DmMessage_NOTE) {
			DmMessageQueue_add(&slf->control_queue, m, mt, DmQueueConflict_REPLACE);
		} else {
			DmMessageQueue_add(&slf->control_queue, m, mt, DmQueueConflict_APPEND);
		}
	}

	// If we don't yet have a command, add it!
	DmMessage cmd;
	memset(&cmd, 0, sizeof cmd);
	cmd.type = DmMessage_COMMAND;
	cmd.command.command = DmCommand_GROOVE;
	cmd.command.groove_level = 1;
	cmd.command.start = begin;
	for (uint32_t i = 0; i < slf->layer_count; ++i) {
		cmd.command.layer = i;
		DmMessageQueue_add(
		    &slf->control_queue, &cmd, DmPerformance_getPrepareTime(slf, begin), DmQueueConflict_KEEP);
	}

	slf->segment = DmSegment_retain(sgt);
	slf->segment_start = begin;
	slf->segment_offset = start;

	// If required, schedule to loop this segment.
	if (msg->loop < sgt->repeats) {
		DmMessage m;
		m.type = DmMessage_SEGMENT;
		m.time = 0;
		m.segment.segment = sgt;
		m.segment.loop = msg->loop + 1;
		m.segment.natural = true;

		DmPerformance_queueSegment(slf, &m, begin + slf->segment->length, DmQueueConflict_KEEP);
	} else if (slf->end_callback != NULL) {
		DmMessage m;
		memset(&m, 0, sizeof m);
		m.type = DmMessage_SEGMENT_END;
		m.segment.start = begin + slf->segment->length;

		// What follows is asked for while there is still time to prepare it.
		uint32_t const lead = slf->carry_notes ? DmInt_MAX_LEAD : 0;
		DmMessageQueue_add(&slf->control_queue,
		                   &m,
		                   slf->segment->length > lead ? m.segment.start - lead : begin,
		                   DmQueueConflict_REPLACE);
	}

	for (size_t i = 0; i < requests.length; ++i) {
		DmMessageQueue_add(&slf->control_queue, &requests.data[i], requests.data[i].time, DmQueueConflict_REPLACE);
	}

	DmMessageList_free(&requests);
}

static bool DmPerformance_hasWork(DmPerformance* slf, uint32_t until) {
	bool work = DmMessageQueue_hasWork(&slf->control_queue, until);
	for (uint32_t i = 0; i < slf->layer_count && !work; ++i) {
		work = DmMessageQueue_hasWork(&slf->layers[i].queue, until);
	}

	return work;
}

static void DmPerformance_handleMessage(DmPerformance* slf, DmMessage* msg) {
	switch (msg->type) {
	case DmMessage_SEGMENT:
		// A segment requested for the moment this one begins takes its place.
		if (msg->segment.natural && DmMessageQueue_hasRequest(&slf->control_queue, msg->segment.start)) {
			break;
		}

		// The playing segment changes something in its last beat. It comes first.
		if (slf->time < msg->segment.start && DmPerformance_hasWork(slf, msg->segment.start)) {
			DmMessageQueue_add(&slf->control_queue, msg, msg->segment.start, DmQueueConflict_APPEND);
			break;
		}

		Dm_report(DmLogLevel_TRACE,
		          "DmPerformance(Message): time=%d type=segment-change start=%d name=\"%s\"",
		          slf->time,
		          (int) max_s32((int32_t) msg->segment.start, (int32_t) slf->time),
		          msg->segment.segment != NULL ? msg->segment.segment->info.unam : "");

		DmPerformance_handleSegmentMessage(slf, &msg->segment);
		break;
	case DmMessage_STYLE:
		Dm_report(DmLogLevel_TRACE,
		          "DmPerformance(Message): time=%d type=style-change name=\"%s\"",
		          slf->time,
		          msg->style.style->info.unam);

		DmPerformance_handleStyleMessage(slf, &msg->style);
		break;
	case DmMessage_TIME_SIGNATURE:
		Dm_report(DmLogLevel_TRACE,
		          "DmPerformance(Message): time=%d type=time-signature value=%d/%d",
		          slf->time,
		          msg->time_signature.signature.beats_per_measure,
		          msg->time_signature.signature.beat);

		// A style measures its patterns by its own signature.
		if (slf->layers[0].style == NULL) {
			slf->time_signature = msg->time_signature.signature;
			slf->signature_start = slf->time;
		}
		break;
	case DmMessage_SEGMENT_END: {
		Dm_report(DmLogLevel_TRACE, "DmPerformance(Message): time=%d type=segment-end", slf->time);

		// A segment requested for this very moment is the one that follows.
		if (DmMessageQueue_hasRequest(&slf->control_queue, msg->segment.start)) {
			break;
		}

		DmMessage next;
		memset(&next, 0, sizeof next);
		next.type = DmMessage_SEGMENT;
		next.segment.natural = true;
		next.segment.segment = slf->end_callback != NULL ? slf->end_callback(slf->end_context) : NULL;
		if (next.segment.segment != NULL && !next.segment.segment->downloaded) {
			Dm_report(DmLogLevel_ERROR, "DmPerformance: The segment given to follow has not been downloaded");
			next.segment.segment = NULL;
		}

		DmPerformance_queueSegment(slf, &next, msg->segment.start, DmQueueConflict_APPEND);
		break;
	}
	case DmMessage_BAND:
		Dm_report(DmLogLevel_TRACE,
		          "DmPerformance(Message): time=%d type=band-change name=\"%s\"",
		          slf->time,
		          msg->band.band->info.unam);

		DmBand_release(slf->band);
		slf->band = DmBand_retain(msg->band.band);
		DmSynth_sendBandUpdate(&slf->synth, msg->band.band);
		break;
	case DmMessage_TEMPO:
		Dm_report(DmLogLevel_TRACE,
		          "DmPerformance(Message): time=%d type=tempo-change value=%f",
		          slf->time,
		          msg->tempo.tempo);

		slf->tempo = msg->tempo.tempo;
		break;
	case DmMessage_COMMAND:
		Dm_report(DmLogLevel_TRACE,
		          "DmPerformance(Message): time=%d type=command-change value=%d groove=%d groove-range=%d",
		          slf->time,
		          msg->command.command,
		          msg->command.groove_level,
		          msg->command.groove_range);

		DmPerformance_handleCommandMessage(slf, &msg->command);
		break;
	case DmMessage_CHORD:
		Dm_report(DmLogLevel_TRACE,
		          "DmPerformance(Message): time=%d type=chord-change name=\"%s\"",
		          slf->time,
		          msg->chord.name);

		slf->chord = msg->chord;
		break;
	case DmMessage_NOTE:
		Dm_report(DmLogLevel_TRACE,
		          "DmPerformance(Message): time=%d type=note-%s channel=%d value=%d velocity=%d",
		          slf->time,
		          msg->note.on ? "on" : "off",
		          msg->note.channel,
		          msg->note.note,
		          msg->note.velocity);

		if (msg->note.on) {
			DmSynth_sendNoteOn(&slf->synth, msg->note.channel, msg->note.note, msg->note.velocity);
		} else {
			DmSynth_sendNoteOff(&slf->synth, msg->note.channel, msg->note.note);
		}
		break;
	case DmMessage_CONTROL:
		Dm_report(DmLogLevel_TRACE,
		          "DmPerformance(Message): time=%d type=control-change channel=%d control=%d value=%f",
		          slf->time,
		          msg->control.channel,
		          msg->control.control,
		          msg->control.value);

		DmSynth_sendControl(&slf->synth, msg->control.channel, msg->control.control, msg->control.value);

		if (msg->control.reset) {
			DmSynth_sendControlReset(&slf->synth, msg->control.channel, msg->control.control, msg->control.reset_value);
		} else {
			DmSynth_sendControlReset(&slf->synth, msg->control.channel, msg->control.control, msg->control.value);
		}

		break;
	case DmMessage_PITCH_BEND:
		Dm_report(DmLogLevel_TRACE,
		          "DmPerformance(Message): time=%d type=pitch-bend channel=%d value=%d",
		          slf->time,
		          msg->pitch_bend.channel,
		          msg->pitch_bend.value);

		DmSynth_sendPitchBend(&slf->synth, msg->pitch_bend.channel, msg->pitch_bend.value);
		if (msg->pitch_bend.reset) {
			DmSynth_sendPitchBendReset(&slf->synth, msg->pitch_bend.channel, msg->pitch_bend.reset_value);
		}

		break;
	default:
		Dm_report(DmLogLevel_ERROR, "DmPerformance: Message type %d not implemented", msg->type);
		break;
	}
}

DmResult DmPerformance_renderPcm(DmPerformance* slf, void* buf, size_t len, DmRenderOptions opts) {
	if (slf == NULL || buf == NULL) {
		return DmResult_INVALID_ARGUMENT;
	}

	if ((opts & DmRender_STEREO) && (len % 2 != 0)) {
		return DmResult_INVALID_ARGUMENT;
	}

	uint8_t const channels = opts & DmRender_STEREO ? 2 : 1;

	DmMessage msg_ctrl;
	DmMessage msg_midi;

	if (mtx_lock(&slf->lock) != thrd_success) {
		return DmResult_MUTEX_ERROR;
	}

	size_t sample = 0;
	while (sample < len) {

		bool ok_ctrl = DmMessageQueue_get(&slf->control_queue, &msg_ctrl);
		bool ok_midi = false;

		// The earliest of the layers' messages
		DmMessageQueue* midi_queue = NULL;
		for (uint32_t i = 0; i < slf->layer_count; ++i) {
			DmMessage msg_layer;
			if (DmMessageQueue_get(&slf->layers[i].queue, &msg_layer) &&
			    (!ok_midi || msg_layer.time < msg_midi.time)) {
				msg_midi = msg_layer;
				midi_queue = &slf->layers[i].queue;
				ok_midi = true;
			}
		}

		// The sequence's messages go with the pattern's, the sequence first.
		DmMessage msg_sequence;
		if (DmMessageQueue_get(&slf->sequence_queue, &msg_sequence) &&
		    (!ok_midi || msg_sequence.time <= msg_midi.time)) {
			msg_midi = msg_sequence;
			midi_queue = &slf->sequence_queue;
			ok_midi = true;
		}

		DmMessage msg_motif;
		if (DmMessageQueue_get(&slf->motif_queue, &msg_motif) && (!ok_midi || msg_motif.time < msg_midi.time)) {
			msg_midi = msg_motif;
			midi_queue = &slf->motif_queue;
			ok_midi = true;
		}

		if (!ok_ctrl && !ok_midi) {
			// No more messages to process.
			break;
		}

		if (ok_ctrl && ok_midi) {
			// Both queues have a message, choose the one that happens
			// earlier while preferring control messages
			ok_ctrl = msg_ctrl.time <= msg_midi.time;
			ok_midi = msg_midi.time < msg_ctrl.time;
		}

		DmMessage msg;
		DmMessage_copy(ok_ctrl ? &msg_ctrl : &msg_midi, &msg, -1);

		uint32_t time_offset = (uint32_t) max_s32((int) msg.time - (int) slf->time, 0);
		uint32_t offset_samples =
		    Dm_getSampleCountForDuration(time_offset, slf->time_signature, slf->tempo, slf->sample_rate, channels);

		// Not upstream: take off what the last call rendered past the tick it counted to.
		// Without it the tempo would depend on the size of the buffers asked for.
		if (slf->time_fraction != 0) {
			double ticks_per_sample =
			    Dm_getTicksPerSample(slf->time_signature, slf->tempo, slf->sample_rate) / channels;
			double exact = ((double) time_offset - slf->time_fraction) / ticks_per_sample;
			offset_samples = exact > 0 ? (uint32_t) exact : 0;
		}

		if (offset_samples > len - sample) {
			// The next message does not fall into this render call (i.e. it happens after the number of
			// samples left to process)
			break;
		}

		// Eliminate crackling when rendering stereo audio. This is required so that we always output the
		// same number of samples for each channel.
		if ((opts & DmRender_STEREO)) {
			offset_samples += offset_samples % 2;
			time_offset = Dm_getDurationForSampleCount(offset_samples,
			                                           slf->time_signature,
			                                           slf->tempo,
			                                           slf->sample_rate,
			                                           channels);
		}

		// Render the samples from now until the message occurs and advance the buffer pointer
		// and time and sample counters.
		if (offset_samples > 0) {
			size_t bytes_rendered = DmSynth_render(&slf->synth, buf, offset_samples, opts);
			buf = (uint8_t*) buf + bytes_rendered;
		}

		sample += offset_samples;
		if (slf->time_fraction != 0) {
			slf->time = (uint32_t) max_s32((int) msg.time, (int) slf->time);
			slf->time_fraction = 0;
		} else {
			slf->time += time_offset;
		}

		// Handle the next message
		if (ok_ctrl) {
			DmMessageQueue_pop(&slf->control_queue);
		} else {
			DmMessageQueue_pop(midi_queue);
		}

		DmPerformance_handleMessage(slf, &msg);
		DmMessage_free(&msg);
	}

	// Render the remaining samples
	uint32_t remaining_samples = (uint32_t) (len - sample);
	(void) DmSynth_render(&slf->synth, buf, remaining_samples, opts);

	// Not upstream: the lock covers this part too, because it also moves the clock and runs the synthesizer
	double const elapsed = slf->time_fraction +
	    Dm_getTicksPerSample(slf->time_signature, slf->tempo, slf->sample_rate) / channels * remaining_samples;
	uint32_t const ticks = (uint32_t) round(elapsed);
	slf->time += ticks;
	slf->time_fraction = elapsed - ticks;

	(void) mtx_unlock(&slf->lock);
	return DmResult_SUCCESS;
}

DmResult DmPerformance_playBand(DmPerformance* slf, DmStyle* style, char const* band) {
	if (slf == NULL || style == NULL || band == NULL) {
		return DmResult_INVALID_ARGUMENT;
	}

	DmBand* bnd = DmStyle_findBand(style, band);
	if (bnd == NULL) {
		return DmResult_NOT_FOUND;
	}

	if (mtx_lock(&slf->lock) != thrd_success) {
		return DmResult_MUTEX_ERROR;
	}

	DmResult rv = DmSynth_addInstruments(&slf->synth, bnd);
	if (rv == DmResult_SUCCESS) {
		DmSynth_sendBandUpdate(&slf->synth, bnd);
	}

	(void) mtx_unlock(&slf->lock);
	return rv;
}

DmResult DmPerformance_playMotif(DmPerformance* slf, DmStyle* style, char const* motif, DmTiming timing) {
	if (slf == NULL || style == NULL || motif == NULL) {
		return DmResult_INVALID_ARGUMENT;
	}

	DmPattern* pttn = DmStyle_findMotif(style, motif);
	if (pttn == NULL) {
		return DmResult_NOT_FOUND;
	}

	if (mtx_lock(&slf->lock) != thrd_success) {
		return DmResult_MUTEX_ERROR;
	}

	// It follows the chords and mutes of the segment it plays over.
	DmPatternPlace place;
	place.segment = slf->segment;
	place.group = DmInt_GROUP_ALL;
	place.time = Dm_getBoundaryOffset(slf, timing);
	place.segment_time = (place.time > slf->segment_start ? place.time - slf->segment_start : 0) + slf->segment_offset;
	place.end = place.time + Dm_getMeasureLength(style->time_signature) * pttn->length_measures;
	place.out = &slf->motif_queue;

	DmResult rv = DmPattern_generateMessages(pttn, style, &place, 0);
	(void) mtx_unlock(&slf->lock);
	return rv;
}

DmResult
DmPerformance_playTransition(DmPerformance* slf, DmSegment* sgt, DmEmbellishmentType embellishment, DmTiming timing) {
	if (slf == NULL || sgt == NULL) {
		return DmResult_INVALID_ARGUMENT;
	}

	// If no segment is currently playing, simply start playing the
	// new segment without a transition.
	if (slf->segment == NULL) {
		return DmPerformance_playSegment(slf, sgt, timing);
	}

	if (!sgt->downloaded) {
		return DmResult_INVALID_ARGUMENT;
	}

	DmSegment* transition = NULL;
	DmResult rv = Dm_composeTransition(slf->layers[0].style, slf->band, &slf->chord, sgt, embellishment, &transition);
	if (rv != DmResult_SUCCESS) {
		return rv;
	}

	rv = DmPerformance_playSegment(slf, transition, timing);
	if (rv != DmResult_SUCCESS) {
		return rv;
	}

	DmSegment_release(transition);
	return DmResult_SUCCESS;
}

void DmPerformance_setVolume(DmPerformance* slf, float vol) {
	if (slf == NULL) {
		return;
	}

	DmSynth_setVolume(&slf->synth, vol);
}
