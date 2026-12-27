// Copyright © 2024. GothicKit Contributors
// SPDX-License-Identifier: MIT-Modern-Variant
#include "_Internal.h"

#include <stdlib.h>

DmResult DmStyle_create(DmStyle** slf) {
	if (slf == NULL) {
		return DmResult_INVALID_ARGUMENT;
	}

	DmStyle* new = *slf = Dm_alloc(sizeof *new);
	if (new == NULL) {
		return DmResult_MEMORY_EXHAUSTED;
	}

	new->reference_count = 1;

	DmBandList_init(&new->bands);
	DmPartList_init(&new->parts);
	DmPatternList_init(&new->patterns);

	return DmResult_SUCCESS;
}

DmStyle* DmStyle_retain(DmStyle* slf) {
	if (slf == NULL) {
		return NULL;
	}

	(void) atomic_fetch_add(&slf->reference_count, 1);
	return slf;
}

void DmStyle_release(DmStyle* slf) {
	if (slf == NULL) {
		return;
	}

	size_t refs = atomic_fetch_sub(&slf->reference_count, 1) - 1;
	if (refs > 0) {
		return;
	}

	DmPatternList_free(&slf->patterns);
	DmBandList_free(&slf->bands);
	DmPartList_free(&slf->parts);
	Dm_free(slf->backing_memory);
	Dm_free(slf);
}

DmResult DmStyle_download(DmStyle* slf, DmLoader* loader) {
	if (slf == NULL || loader == NULL) {
		return DmResult_INVALID_ARGUMENT;
	}

	DmResult rv = DmResult_SUCCESS;
	for (size_t i = 0; i < slf->bands.length; ++i) {
		rv = DmBand_download(slf->bands.data[i], loader);
		if (rv != DmResult_SUCCESS) {
			break;
		}
	}

	return rv;
}

DmPart* DmStyle_findPart(DmStyle* slf, DmPartReference* pref) {
	if (slf == NULL || pref == NULL) {
		return NULL;
	}

	for (size_t i = 0; i < slf->parts.length; ++i) {
		if (DmGuid_equals(&slf->parts.data[i].part_id, &pref->part_id)) {
			return &slf->parts.data[i];
		}
	}

	return NULL;
}

DmBand* DmStyle_findBand(DmStyle const* slf, char const* name) {
	for (size_t i = 0; slf != NULL && i < slf->bands.length; ++i) {
		if (Dm_equalNames(slf->bands.data[i]->info.unam, name)) {
			return slf->bands.data[i];
		}
	}

	return NULL;
}

DmPattern* DmStyle_findMotif(DmStyle const* slf, char const* name) {
	for (size_t i = 0; slf != NULL && i < slf->patterns.length; ++i) {
		DmPattern* pttn = &slf->patterns.data[i];
		if (pttn->embellishment == DmInt_EMBELLISHMENT_MOTIF && Dm_equalNames(pttn->info.unam, name)) {
			return pttn;
		}
	}

	return NULL;
}

bool DmStyle_hasBand(DmStyle const* slf, char const* name) {
	return DmStyle_findBand(slf, name) != NULL;
}

bool DmStyle_hasMotif(DmStyle const* slf, char const* name) {
	return DmStyle_findMotif(slf, name) != NULL;
}

static uint32_t Dm_toEmbellishmentFlagset(DmCommandType cmd) {
	uint32_t f = 0;

	if (cmd & DmCommand_FILL) {
		f |= 1;
	}

	if (cmd & DmCommand_INTRO) {
		f |= 2;
	}

	if (cmd & DmCommand_BREAK) {
		f |= 4;
	}

	if (cmd & DmCommand_END) {
		f |= 8;
	}

	return f;
}

static bool DmStyle_patternHasNotes(DmStyle* slf, DmPattern* pttn) {
	for (size_t i = 0; i < pttn->parts.length; ++i) {
		DmPart* part = DmStyle_findPart(slf, &pttn->parts.data[i]);
		if (part != NULL && part->note_count != 0) {
			return true;
		}
	}

	return false;
}

// See: https://documentation.help/DirectMusic/howmusicvariesduringplayback.htm
DmPattern* DmStyle_getRandomPattern(DmStyle* slf, uint32_t groove, DmCommandType cmd) {
	uint32_t embellishment = Dm_toEmbellishmentFlagset(cmd);

	// Select a random pattern according to the current groove level.
	// TODO(lmichaelis): This behaviour seems to be associated with DX < 8 only, newer versions should
	//                   have some way of defining how to select the pattern if more than 1 choice is available
	//                   but I couldn't find it.

	// Not upstream: the patterns whose groove level is nearest, because DirectMusic never falls silent for want of one
	uint32_t nearest = UINT32_MAX;
	uint32_t count = 0;
	bool has_notes = false;
	DmPattern* choice = NULL;

	for (size_t i = 0; i < slf->patterns.length; ++i) {
		DmPattern* pttn = &slf->patterns.data[i];

		// Patterns with a differing embellishment are not supported
		if (pttn->embellishment != embellishment && !(pttn->embellishment & embellishment)) {
			continue;
		}

		uint32_t distance = 0;
		if (groove < pttn->groove_bottom) {
			distance = pttn->groove_bottom - groove;
		} else if (groove > pttn->groove_top) {
			distance = groove - pttn->groove_top;
		}

		if (distance > nearest || (distance != 0 && cmd != DmCommand_GROOVE)) {
			continue;
		}

		// Fix for Gothic 2 in which some patterns are empty but have a groove range of 1-100 with no embellishment
		// set.
		// Not upstream: only the empty ones, and only next to one with notes. An empty pattern is also how a
		// layer is told to rest, so it has to play when it is all there is.
		bool const notes = DmStyle_patternHasNotes(slf, pttn);
		if (distance < nearest || (notes && !has_notes)) {
			nearest = distance;
			has_notes = notes;
			count = 0;
		} else if (!notes && has_notes && pttn->length_measures == 1) {
			continue;
		}

		// Each of the patterns seen so far is as likely.
		count += 1;
		if (Dm_rand() % count == 0) {
			choice = pttn;
		}
	}

	return choice;
}

void DmPart_init(DmPart* slf) {
	if (slf == NULL) {
		return;
	}

	memset(slf, 0, sizeof *slf);
}

void DmPart_free(DmPart* slf) {
	if (slf == NULL) {
		return;
	}

	Dm_free(slf->notes);
	Dm_free(slf->curves);
}

// Not upstream: the variations that may be played, as a mask, because any of the 32 may be
uint32_t DmPart_getValidVariations(DmPart const* slf) {
	uint32_t valid = 0;
	for (uint32_t i = 0; slf != NULL && i < 32; ++i) {
		if ((slf->variation_choices[i] & 0x0FFFFFFF) != 0) {
			valid |= 1u << i;
		}
	}

	return valid;
}

// How far ahead of a pattern's start its notes may play.
uint32_t DmStyle_getLead(DmStyle const* slf) {
	int32_t lead = 0;
	for (size_t i = 0; slf != NULL && i < slf->parts.length; ++i) {
		DmPart const* part = &slf->parts.data[i];
		uint32_t const valid = DmPart_getValidVariations(part);
		for (uint32_t j = 0; j < part->note_count; ++j) {
			DmNote const* note = &part->notes[j];
			if (note->variation & valid) {
				int32_t const at = Dm_getTimeOffset(note->grid_start, note->time_offset, part->time_signature);
				lead = max_s32(lead, (int32_t) note->time_range / 2 - at);
			}
		}
	}

	return (uint32_t) clamp_s32(lead, 0, DmInt_MAX_LEAD);
}

// The variation at \p index among those in \p valid, counting round.
uint32_t DmPart_pickVariation(uint32_t valid, uint32_t index) {
	uint32_t count = 0;
	for (uint32_t i = 0; i < 32; ++i) {
		count += (valid >> i) & 1;
	}

	index = count != 0 ? index % count : 0;
	for (uint32_t i = 0; i < 32; ++i) {
		if (((valid >> i) & 1) && index-- == 0) {
			return i;
		}
	}

	return 0;
}

void DmPartReference_init(DmPartReference* slf) {
	if (slf == NULL) {
		return;
	}

	memset(slf, 0, sizeof *slf);
}

void DmPartReference_free(DmPartReference* slf) {
	(void) slf;
}

void DmPattern_init(DmPattern* slf) {
	if (slf == NULL) {
		return;
	}

	memset(slf, 0, sizeof *slf);
	DmPartReferenceList_init(&slf->parts);
}

void DmPattern_free(DmPattern* slf) {
	if (slf == NULL) {
		return;
	}

	DmPartReferenceList_free(&slf->parts);
	Dm_free(slf->rhythm);
	slf->rhythm = NULL;
	slf->rhythm_len = 0;
}
