// Copyright © 2024. GothicKit Contributors
// SPDX-License-Identifier: MIT-Modern-Variant
#include "_Internal.h"

DmResult DmSegment_create(DmSegment** slf) {
	if (slf == NULL) {
		return DmResult_INVALID_ARGUMENT;
	}

	DmSegment* new = *slf = Dm_alloc(sizeof *new);
	if (new == NULL) {
		return DmResult_MEMORY_EXHAUSTED;
	}

	new->reference_count = 1;

	DmMessageList_init(&new->messages);
	DmSequenceList_init(&new->sequence);
	DmMuteList_init(&new->mutes);

	return DmResult_SUCCESS;
}

DmSegment* DmSegment_retain(DmSegment* slf) {
	if (slf == NULL) {
		Dm_report(DmLogLevel_ERROR, "DmSegment: NULL passed to `DmSegment_release`");
		return NULL;
	}

	(void) atomic_fetch_add(&slf->reference_count, 1);
	return slf;
}

void DmSegment_release(DmSegment* slf) {
	if (slf == NULL) {
		Dm_report(DmLogLevel_WARN, "DmSegment: NULL passed to `DmSegment_release`");
		return;
	}

	size_t refs = atomic_fetch_sub(&slf->reference_count, 1) - 1;
	if (refs > 0) {
		return;
	}

	DmMessageList_free(&slf->messages);
	DmSequenceList_free(&slf->sequence);
	DmMuteList_free(&slf->mutes);
	Dm_free(slf->backing_memory);
	Dm_free(slf);
}

DmResult DmSegment_download(DmSegment* slf, DmLoader* loader) {
	if (slf == NULL || loader == NULL) {
		return DmResult_INVALID_ARGUMENT;
	}

	if (slf->downloaded) {
		Dm_report(DmLogLevel_INFO, "DmSegment: Skipping download of segment %s: Already downloaded", slf->info.unam);
		return DmResult_SUCCESS;
	}

	DmResult rv = DmResult_SUCCESS;
	for (size_t i = 0; i < slf->messages.length; ++i) {
		DmMessage* msg = slf->messages.data + i;

		if (msg->type == DmMessage_BAND) {
			rv = DmBand_download(msg->band.band, loader);
		} else if (msg->type == DmMessage_STYLE) {
			rv = DmLoader_getStyle(loader, &msg->style.reference, &msg->style.style);

			// Not upstream: a style that cannot be found does not stop the rest from playing
			if (rv == DmResult_NOT_FOUND) {
				Dm_report(DmLogLevel_WARN, "DmSegment: Segment %s lacks a style", slf->info.unam);
				msg->style.style = NULL;
				rv = DmResult_SUCCESS;
				continue;
			}

			if (rv != DmResult_SUCCESS) {
				break;
			}

			rv = DmStyle_download(msg->style.style, loader);
			slf->lead = (uint32_t) max_s32((int32_t) slf->lead, (int32_t) DmStyle_getLead(msg->style.style));
		}

		if (rv != DmResult_SUCCESS) {
			break;
		}
	}

	slf->downloaded = true;
	return rv;
}

// Not upstream: the chord in force until a segment names one, DirectMusic's default.
// A root of 0 would put every chord relative note of a style an octave low.
DmMessage_Chord const* Dm_getDefaultChord(void) {
	static DmMessage_Chord const CHORD = {
	    .type = DmMessage_CHORD,
	    .group = DmInt_GROUP_ALL,
	    .subchord_count = 1,
	    .subchords = {{.chord_pattern = 1, .scale_pattern = 0xab5ab5, .levels = 0xFFFFFFFF, .chord_root = 12}},
	};
	return &CHORD;
}

DmMessage_Chord const* DmSegment_getChord(DmSegment const* slf, uint32_t group, uint32_t time) {
	DmMessage_Chord const* chord = NULL;
	for (size_t i = 0; slf != NULL && i < slf->messages.length; ++i) {
		DmMessage const* msg = &slf->messages.data[i];
		if (msg->type != DmMessage_CHORD || !(msg->chord.group & group) || msg->chord.subchord_count == 0) {
			continue;
		}

		// A time of -1 is the segment's start.
		uint32_t const at = msg->time == 0xFFFFFFFF ? 0 : msg->time;
		if (at <= time && (chord == NULL || at >= chord->time || chord->time == 0xFFFFFFFF)) {
			chord = &msg->chord;
		}
	}

	return chord != NULL ? chord : Dm_getDefaultChord();
}

uint32_t DmSegment_getChannel(DmSegment const* slf, uint32_t group, uint32_t channel, uint32_t time) {
	uint32_t to = channel;
	for (size_t i = 0; slf != NULL && i < slf->mutes.length; ++i) {
		DmMute const* mute = &slf->mutes.data[i];
		if ((mute->group & group) && mute->channel == channel && mute->time <= time) {
			to = mute->map;
		}
	}

	return to;
}

DmGuid const* DmSegment_getGuid(DmSegment const* slf) {
	if (slf == NULL) {
		Dm_report(DmLogLevel_ERROR, "DmSegment: NULL passed to `DmSegment_getGuid`");
		return NULL;
	}

	return &slf->guid;
}

char const* DmSegment_getName(DmSegment const* slf) {
	if (slf == NULL) {
		Dm_report(DmLogLevel_ERROR, "DmSegment: NULL passed to `DmSegment_getName`");
		return NULL;
	}

	return slf->info.unam;
}

double DmSegment_getLength(DmSegment const* slf) {
	if (slf == NULL) {
		Dm_report(DmLogLevel_ERROR, "DmSegment: NULL passed to `DmSegment_getLength`");
		return 0;
	}

	// NOTE: This assumes that the tempo messages are ordered from earliest to latest
	DmTimeSignature signature = {4, 4, 4};
	uint32_t offset = 0;
	double tempo = 100.;
	double duration = 0;

	for (unsigned i = 0; i < slf->messages.length; ++i) {
		DmMessage* msg = &slf->messages.data[i];
		if (msg->type != DmMessage_TEMPO) {
			continue;
		}

		// Not upstream: a tempo track may run on past the segment's end, and the subtraction below would then wrap
		if (msg->time != 0xffffffff && msg->time >= slf->length) {
			break;
		}

		uint32_t ticks = msg->time == 0xffffffff ? 0 : msg->time - offset;
		tempo = msg->tempo.tempo;

		duration += ticks / Dm_getTicksPerSecond(signature, tempo);
		offset += ticks;
	}

	uint32_t ticks = slf->length - offset;
	duration += ticks / Dm_getTicksPerSecond(signature, tempo);

	return duration;
}

uint32_t DmSegment_getResolution(DmSegment const* slf) {
	return slf != NULL ? (uint32_t) slf->resolution : 0;
}

uint32_t DmSegment_getRepeats(DmSegment const* slf) {
	if (slf == NULL) {
		Dm_report(DmLogLevel_ERROR, "DmSegment: NULL passed to `DmSegment_getRepeats`");
		return 0;
	}

	return slf->repeats;
}
