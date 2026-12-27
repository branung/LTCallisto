// Copyright © 2024. GothicKit Contributors
// SPDX-License-Identifier: MIT-Modern-Variant
#include "_Internal.h"

static DmResult DmSegment_parseTempoTrack(DmMessageList* slf, DmRiff* rif) {
	uint32_t item_size = 0;
	DmRiff_readDword(rif, &item_size);

	DmMessage msg;
	uint32_t item_count = (rif->len - rif->pos) / item_size;
	for (uint32_t i = 0; i < item_count; ++i) {
		uint32_t end_position = rif->pos + item_size;

		memset(&msg, 0, sizeof msg);
		msg.type = DmMessage_TEMPO;

		DmRiff_readDword(rif, &msg.time);

		uint32_t pad;
		DmRiff_readDword(rif, &pad);

		DmRiff_readDouble(rif, &msg.tempo.tempo);

		DmResult rv = DmMessageList_add(slf, msg);
		if (rv != DmResult_SUCCESS) {
			return rv;
		}

		rif->pos = end_position;
	}

	return DmResult_SUCCESS;
}

// DMUS_IO_TIMESIGNATURE_ITEM
static DmResult DmSegment_parseTimeSignatureTrack(DmMessageList* slf, DmRiff* rif) {
	uint32_t item_size = 0;
	DmRiff_readDword(rif, &item_size);
	if (item_size < 8) {
		return DmResult_SUCCESS;
	}

	uint32_t item_count = (rif->len - rif->pos) / item_size;
	for (uint32_t i = 0; i < item_count; ++i) {
		uint32_t end_position = rif->pos + item_size;

		DmMessage msg;
		memset(&msg, 0, sizeof msg);
		msg.type = DmMessage_TIME_SIGNATURE;
		DmRiff_readDword(rif, &msg.time);
		DmTimeSignature_parse(&msg.time_signature.signature, rif);

		if (msg.time_signature.signature.beats_per_measure != 0 && msg.time_signature.signature.grids_per_beat != 0) {
			DmResult rv = DmMessageList_add(slf, msg);
			if (rv != DmResult_SUCCESS) {
				return rv;
			}
		}

		rif->pos = end_position;
	}

	return DmResult_SUCCESS;
}

// A sequence track: plain notes and controller curves, placed in music time rather than on a style's grid. An event
// plays at its time plus its offset.
uint32_t DmCurve_getSequenceTime(uint32_t time, int16_t offset) {
	int64_t at = (int64_t) (int32_t) time + offset;
	return at < 0 ? 0 : (uint32_t) at;
}

// DMUS_IO_SEQ_ITEM
static DmResult DmSegment_parseSequenceNotes(DmSequenceList* slf, DmRiff* rif) {
	uint32_t item_size = 0;
	DmRiff_readDword(rif, &item_size);
	if (item_size < 17) {
		return DmResult_SUCCESS;
	}

	uint32_t item_count = (rif->len - rif->pos) / item_size;
	for (uint32_t i = 0; i < item_count; ++i) {
		uint32_t end_position = rif->pos + item_size;

		uint32_t time = 0, duration = 0, channel = 0;
		int16_t offset = 0;
		uint8_t status = 0, byte1 = 0, byte2 = 0;
		DmRiff_readDword(rif, &time);
		DmRiff_readDword(rif, &duration);
		DmRiff_readDword(rif, &channel);
		DmRiff_readShort(rif, &offset);
		DmRiff_readByte(rif, &status);
		DmRiff_readByte(rif, &byte1);
		DmRiff_readByte(rif, &byte2);
		rif->pos = end_position;

		DmSequenceItem item;
		memset(&item, 0, sizeof item);
		item.origin = time;

		DmMessage msg;
		memset(&msg, 0, sizeof msg);
		msg.time = DmCurve_getSequenceTime(time, offset);

		DmResult rv = DmResult_SUCCESS;
		switch (status & 0xF0) {
		case 0x90:
			msg.type = DmMessage_NOTE;
			msg.note.on = true;
			msg.note.note = byte1;
			msg.note.velocity = byte2;
			msg.note.channel = channel;
			item.message = msg;
			rv = DmSequenceList_add(slf, item);

			if (rv == DmResult_SUCCESS) {
				msg.note.on = false;
				msg.time += (int32_t) duration > 0 ? duration : 1;
				item.message = msg;
				rv = DmSequenceList_add(slf, item);
			}
			break;
		case 0xB0:
			msg.type = DmMessage_CONTROL;
			msg.control.control = byte1;
			msg.control.value = (float) byte2 / 127.f;
			msg.control.channel = channel;
			item.message = msg;
			rv = DmSequenceList_add(slf, item);
			break;
		case 0xE0:
			msg.type = DmMessage_PITCH_BEND;
			msg.pitch_bend.value = byte1 | (byte2 << 7);
			msg.pitch_bend.channel = channel;
			item.message = msg;
			rv = DmSequenceList_add(slf, item);
			break;
		default:
			Dm_report(DmLogLevel_DEBUG, "DmSegment: Sequence event with status %02x not implemented", status);
			break;
		}

		if (rv != DmResult_SUCCESS) {
			return rv;
		}
	}

	return DmResult_SUCCESS;
}

// DMUS_IO_CURVE_ITEM
static DmResult DmSegment_parseSequenceCurves(DmSequenceList* slf, DmRiff* rif) {
	uint32_t item_size = 0;
	DmRiff_readDword(rif, &item_size);
	if (item_size < 28) {
		return DmResult_SUCCESS;
	}

	uint32_t item_count = (rif->len - rif->pos) / item_size;
	for (uint32_t i = 0; i < item_count; ++i) {
		uint32_t end_position = rif->pos + item_size;

		DmCurve curve;
		memset(&curve, 0, sizeof curve);

		uint32_t time = 0, channel = 0;
		uint8_t type = 0, shape = 0;
		DmRiff_readDword(rif, &time);
		DmRiff_readDword(rif, &curve.duration);
		DmRiff_readDword(rif, &curve.reset_duration);
		DmRiff_readDword(rif, &channel);
		DmRiff_readShort(rif, &curve.time_offset);
		DmRiff_readShort(rif, &curve.start_value);
		DmRiff_readShort(rif, &curve.end_value);
		DmRiff_readShort(rif, &curve.reset_value);
		DmRiff_readByte(rif, &type);
		DmRiff_readByte(rif, &shape);
		DmRiff_readByte(rif, &curve.cc_data);
		DmRiff_readByte(rif, &curve.flags);
		curve.event_type = type;
		curve.curve_shape = shape;
		rif->pos = end_position;

		DmResult rv = DmCurve_generateSequence(&curve, time, channel, slf);
		if (rv != DmResult_SUCCESS) {
			return rv;
		}
	}

	return DmResult_SUCCESS;
}

static DmResult DmSegment_parseSequenceTrack(DmSequenceList* slf, DmRiff* rif) {
	DmRiff cnk;
	while (DmRiff_readChunk(rif, &cnk)) {
		DmResult rv = DmResult_SUCCESS;
		if (DmRiff_is(&cnk, DM_FOURCC_EVTL, 0)) {
			rv = DmSegment_parseSequenceNotes(slf, &cnk);
		} else if (DmRiff_is(&cnk, DM_FOURCC_CURL, 0)) {
			rv = DmSegment_parseSequenceCurves(slf, &cnk);
		}

		if (rv != DmResult_SUCCESS) {
			return rv;
		}

		DmRiff_reportDone(&cnk);
	}

	return DmResult_SUCCESS;
}

static void DmSegment_parseCommandItem(DmMessage_Command* slf, DmRiff* rif) {
	memset(slf, 0, sizeof *slf);
	slf->type = DmMessage_COMMAND;

	DmRiff_readDword(rif, &slf->time);
	DmRiff_readWord(rif, &slf->measure);
	DmRiff_readByte(rif, &slf->beat);

	uint8_t tmp = 0;
	DmRiff_readByte(rif, &tmp);
	slf->command = tmp;

	DmRiff_readByte(rif, &slf->groove_level);
	DmRiff_readByte(rif, &slf->groove_range);

	DmRiff_readByte(rif, &tmp);
	slf->repeat_mode = tmp;

	// Groove range values above 100 are not allowed. Set it to 0 instead.
	if (slf->groove_range > 100) {
		slf->groove_range = 0;
	}

	// If the groove rand is odd, it is adjusted down.
	// See https://documentation.help/DirectMusic/dmusiocommand.htm
	if ((slf->groove_range % 2) != 0) {
		slf->groove_range -= 1;
	}

	// In DirectMusic versions before DirectX 8, the repetition mode was always `RANDOM`, thus
	// this byte is just padding. Just set it to `RANDOM` if it exceeds the maximum allowed value.
	if (slf->repeat_mode > DmPatternSelect_RANDOM_ROW) {
		slf->repeat_mode = DmPatternSelect_RANDOM;
	}
}

static DmResult DmSegment_parseCommandTrack(DmMessageList* slf, DmRiff* rif, uint32_t group) {
	uint32_t item_size = 0;
	DmRiff_readDword(rif, &item_size);

	DmMessage msg;
	uint32_t item_count = (rif->len - rif->pos) / item_size;
	for (uint32_t i = 0; i < item_count; ++i) {
		uint32_t end_position = rif->pos + item_size;

		DmSegment_parseCommandItem(&msg.command, rif);
		msg.command.group = group;

		DmResult rv = DmMessageList_add(slf, msg);
		if (rv != DmResult_SUCCESS) {
			return rv;
		}

		rif->pos = end_position;
	}

	return DmResult_SUCCESS;
}

static void DmSegment_parseChordItem(DmMessage_Chord* slf, DmRiff* rif) {
	memset(slf, 0, sizeof *slf);
	slf->type = DmMessage_CHORD;

	uint32_t item_size = 0;
	DmRiff_readDword(rif, &item_size);

	// First, parse DMUS_IO_CHORD.
	{
		uint32_t end_position = rif->pos + item_size;

		uint16_t name[16];
		DmRiff_read(rif, name, 16 * sizeof(int16_t));
		(void) Dm_utf16ToUtf8Inline(slf->name, name);

		DmRiff_readDword(rif, &slf->time);
		DmRiff_readWord(rif, &slf->measure);
		DmRiff_readByte(rif, &slf->beat);

		uint8_t silent = 0;
		DmRiff_readByte(rif, &silent);
		slf->silent = silent == 1;

		rif->pos = end_position;
	}

	// Second, parse a list of sub-chords (4 max.)
	DmRiff_readDword(rif, &slf->subchord_count);

	uint32_t max_subchord_count = (sizeof slf->subchords) / (sizeof *slf->subchords);
	if (slf->subchord_count > max_subchord_count) {
		Dm_report(DmLogLevel_WARN,
		          "DmMessage: Chord message reports too many sub-chords: got %d, expected at maximum %d",
		          slf->subchord_count,
		          max_subchord_count);
		slf->subchord_count = max_subchord_count;
	}

	DmRiff_readDword(rif, &item_size);

	for (uint32_t i = 0; i < slf->subchord_count; ++i) {
		uint32_t end_position = rif->pos + item_size;

		DmRiff_readDword(rif, &slf->subchords[i].chord_pattern);
		DmRiff_readDword(rif, &slf->subchords[i].scale_pattern);
		DmRiff_readDword(rif, &slf->subchords[i].inversion_points);
		DmRiff_readDword(rif, &slf->subchords[i].levels);
		DmRiff_readByte(rif, &slf->subchords[i].chord_root);
		DmRiff_readByte(rif, &slf->subchords[i].scale_root);

		rif->pos = end_position;
	}
}

static DmResult DmSegment_parseChordTrack(DmMessageList* slf, DmRiff* rif, uint32_t group) {
	uint32_t crdh = 0;

	DmMessage msg;
	DmRiff cnk;
	while (DmRiff_readChunk(rif, &cnk)) {
		if (DmRiff_is(&cnk, DM_FOURCC_CRDH, 0)) {
			DmRiff_readDword(&cnk, &crdh);
		} else if (DmRiff_is(&cnk, DM_FOURCC_CRDB, 0)) {
			DmSegment_parseChordItem(&msg.chord, &cnk);
			msg.chord.group = group;

			DmResult rv = DmMessageList_add(slf, msg);
			if (rv != DmResult_SUCCESS) {
				return rv;
			}
		}

		DmRiff_reportDone(&cnk);
	}

	return DmResult_SUCCESS;
}

static DmResult DmSegment_parseBandItem(DmMessage_Band* slf, DmRiff* rif) {
	memset(slf, 0, sizeof *slf);
	slf->type = DmMessage_BAND;

	DmRiff cnk;
	while (DmRiff_readChunk(rif, &cnk)) {
		if (DmRiff_is(&cnk, DM_FOURCC_BDIH, 0)) {
			DmRiff_readDword(&cnk, &slf->time);
		} else if (DmRiff_is(&cnk, DM_FOURCC_BD2H, 0)) {
			// Not upstream: DirectX 8's band header, the logical time and then the time the band is really played at
			uint32_t logical = 0;
			DmRiff_readDword(&cnk, &logical);
			DmRiff_readDword(&cnk, &slf->time);
		} else if (DmRiff_is(&cnk, DM_FOURCC_RIFF, DM_FOURCC_DMBD)) {
			DmResult rv = DmBand_create(&slf->band);
			if (rv != DmResult_SUCCESS) {
				return rv;
			}

			rv = DmBand_parse(slf->band, &cnk);
			if (rv != DmResult_SUCCESS) {
				DmBand_release(slf->band);
				return rv;
			}
		}

		DmRiff_reportDone(&cnk);
	}

	return DmResult_SUCCESS;
}

static DmResult DmSegment_parseBandList(DmMessageList* slf, DmRiff* rif) {
	DmMessage msg;
	DmRiff cnk;
	while (DmRiff_readChunk(rif, &cnk)) {
		if (DmRiff_is(&cnk, DM_FOURCC_LIST, DM_FOURCC_LBND)) {
			DmResult rv = DmSegment_parseBandItem(&msg.band, &cnk);
			if (rv != DmResult_SUCCESS) {
				return rv;
			}

			rv = DmMessageList_add(slf, msg);
			if (rv != DmResult_SUCCESS) {
				return rv;
			}
		}

		DmRiff_reportDone(&cnk);
	}

	return DmResult_SUCCESS;
}

static DmResult DmSegment_parseBandTrack(DmMessageList* slf, DmRiff* rif) {
	DmRiff cnk;
	while (DmRiff_readChunk(rif, &cnk)) {
		if (DmRiff_is(&cnk, DM_FOURCC_LIST, DM_FOURCC_LBDL)) {
			DmResult rv = DmSegment_parseBandList(slf, &cnk);
			if (rv != DmResult_SUCCESS) {
				return rv;
			}
		}

		DmRiff_reportDone(&cnk);
	}

	return DmResult_SUCCESS;
}

static void DmSegment_parseStyleItem(DmMessage_Style* slf, DmRiff* rif) {
	memset(slf, 0, sizeof *slf);
	slf->type = DmMessage_STYLE;

	DmRiff cnk;
	while (DmRiff_readChunk(rif, &cnk)) {
		if (DmRiff_is(&cnk, DM_FOURCC_STMP, 0)) {
			DmRiff_readDword(&cnk, &slf->time);
		} else if (DmRiff_is(&cnk, DM_FOURCC_LIST, DM_FOURCC_DMRF)) {
			DmReference_parse(&slf->reference, &cnk);
		}

		DmRiff_reportDone(&cnk);
	}
}

static DmResult DmSegment_parseStyleTrack(DmMessageList* slf, DmRiff* rif, uint32_t group) {
	// Each style track is a layer of its own.
	uint32_t layer = 0;
	for (size_t i = 0; i < slf->length; ++i) {
		if (slf->data[i].type == DmMessage_STYLE && slf->data[i].style.layer >= layer) {
			layer = slf->data[i].style.layer + 1;
		}
	}

	DmMessage msg;
	DmRiff cnk;
	while (DmRiff_readChunk(rif, &cnk)) {
		if (DmRiff_is(&cnk, DM_FOURCC_LIST, DM_FOURCC_STRF)) {
			DmSegment_parseStyleItem(&msg.style, &cnk);
			msg.style.group = group;
			msg.style.layer = layer;

			DmResult rv = DmMessageList_add(slf, msg);
			if (rv != DmResult_SUCCESS) {
				return rv;
			}
		}

		DmRiff_reportDone(&cnk);
	}

	return DmResult_SUCCESS;
}

// DMUS_IO_MUTE
static DmResult DmSegment_parseMuteTrack(DmMuteList* slf, DmRiff* rif, uint32_t group) {
	uint32_t item_size = 0;
	DmRiff_readDword(rif, &item_size);
	if (item_size < 12) {
		return DmResult_SUCCESS;
	}

	uint32_t item_count = (rif->len - rif->pos) / item_size;
	for (uint32_t i = 0; i < item_count; ++i) {
		uint32_t end_position = rif->pos + item_size;

		DmMute mute;
		mute.group = group;
		DmRiff_readDword(rif, &mute.time);
		DmRiff_readDword(rif, &mute.channel);
		DmRiff_readDword(rif, &mute.map);

		DmResult rv = DmMuteList_add(slf, mute);
		if (rv != DmResult_SUCCESS) {
			return rv;
		}

		rif->pos = end_position;
	}

	return DmResult_SUCCESS;
}

static DmResult DmSegment_parseTrack(DmSegment* sgt, DmRiff* rif) {
	DmMessageList* slf = &sgt->messages;

	DmGuid class_id;
	uint32_t position;
	uint32_t group = DmInt_GROUP_ALL;
	uint32_t chunk_id;
	uint32_t chunk_type;

	DmRiff cnk;
	while (DmRiff_readChunk(rif, &cnk)) {
		DmResult rv = DmResult_SUCCESS;
		if (DmRiff_is(&cnk, DM_FOURCC_TRKH, 0)) {
			DmGuid_parse(&class_id, &cnk);
			DmRiff_readDword(&cnk, &position);
			DmRiff_readDword(&cnk, &group);
			DmRiff_readDword(&cnk, &chunk_id);
			DmRiff_readDword(&cnk, &chunk_type);
			if (group == 0) {
				group = DmInt_GROUP_ALL;
			}
		} else if (DmRiff_is(&cnk, DM_FOURCC_TETR, 0)) {
			rv = DmSegment_parseTempoTrack(slf, &cnk);
		} else if (DmRiff_is(&cnk, DM_FOURCC_CMND, 0)) {
			rv = DmSegment_parseCommandTrack(slf, &cnk, group);
		} else if (DmRiff_is(&cnk, DM_FOURCC_LIST, DM_FOURCC_CORD)) {
			rv = DmSegment_parseChordTrack(slf, &cnk, group);
		} else if (DmRiff_is(&cnk, DM_FOURCC_LIST, DM_FOURCC_STTR)) {
			rv = DmSegment_parseStyleTrack(slf, &cnk, group);
		} else if (DmRiff_is(&cnk, DM_FOURCC_MUTE, 0)) {
			rv = DmSegment_parseMuteTrack(&sgt->mutes, &cnk, group);
		} else if (DmRiff_is(&cnk, DM_FOURCC_RIFF, DM_FOURCC_DMBT)) {
			rv = DmSegment_parseBandTrack(slf, &cnk);
		} else if (DmRiff_is(&cnk, DM_FOURCC_SEQT, 0)) {
			rv = DmSegment_parseSequenceTrack(&sgt->sequence, &cnk);
		} else if (DmRiff_is(&cnk, DM_FOURCC_LIST, DM_FOURCC_TIMS)) {
			DmRiff item;
			while (rv == DmResult_SUCCESS && DmRiff_readChunk(&cnk, &item)) {
				if (DmRiff_is(&item, DM_FOURCC_tims, 0)) {
					rv = DmSegment_parseTimeSignatureTrack(slf, &item);
				}
			}
		}

		if (rv != DmResult_SUCCESS) {
			return rv;
		}

		DmRiff_reportDone(&cnk);
	}

	return DmResult_SUCCESS;
}

static DmResult DmSegment_parseTrackList(DmSegment* slf, DmRiff* rif) {
	DmRiff cnk;
	while (DmRiff_readChunk(rif, &cnk)) {
		if (DmRiff_is(&cnk, DM_FOURCC_RIFF, DM_FOURCC_DMTK)) {
			DmResult rv = DmSegment_parseTrack(slf, &cnk);
			if (rv != DmResult_SUCCESS) {
				return rv;
			}
		}

		DmRiff_reportDone(&cnk);
	}

	return DmResult_SUCCESS;
}

DmResult DmSegment_parse(DmSegment* slf, void* buf, size_t len) {
	DmRiff rif;
	if (!DmRiff_init(&rif, buf, len)) {
		Dm_free(buf);
		return DmResult_FILE_CORRUPT;
	}

	slf->backing_memory = buf;

	DmRiff cnk;
	while (DmRiff_readChunk(&rif, &cnk)) {
		if (DmRiff_is(&cnk, DM_FOURCC_SEGH, 0)) {
			DmRiff_readDword(&cnk, &slf->repeats);
			DmRiff_readDword(&cnk, &slf->length);
			DmRiff_readDword(&cnk, &slf->play_start);
			DmRiff_readDword(&cnk, &slf->loop_start);
			DmRiff_readDword(&cnk, &slf->loop_end);
			DmRiff_readDword(&cnk, &slf->resolution);
		} else if (DmRiff_is(&cnk, DM_FOURCC_GUID, 0)) {
			DmGuid_parse(&slf->guid, &cnk);
		} else if (DmRiff_is(&cnk, DM_FOURCC_VERS, 0)) {
			DmVersion_parse(&slf->version, &cnk);
		} else if (DmRiff_is(&cnk, DM_FOURCC_LIST, DM_FOURCC_UNFO)) {
			DmUnfo_parse(&slf->info, &cnk);
		} else if (DmRiff_is(&cnk, DM_FOURCC_LIST, DM_FOURCC_TRKL)) {
			DmSegment_parseTrackList(slf, &cnk);
		}

		DmRiff_reportDone(&cnk);
	}

	return DmResult_SUCCESS;
}
