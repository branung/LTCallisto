// Copyright © 2024. GothicKit Contributors
// SPDX-License-Identifier: MIT-Modern-Variant
#include "_Internal.h"

enum {
	DmInt_MIDI_CC_VOLUME = 7,
	DmInt_MIDI_CC_PAN = 10,
	DmInt_MIDI_CC_EXPRESSION = 11,

	DmInt_MIDI_MAX = 127,
	DmInt_MIDI_VOLUME_DEFAULT = 100,
	DmInt_PITCH_BEND_NEUTRAL = 8192
};

#define DmInt_PAN_CENTER 0.5F
#define DmInt_VOLUME_MAX 1.0F

// A 0..1 controller value as the 0..127 byte MIDI sends.
static int DmSynth_toMidi(float v) {
	int m = (int) (v * (float) DmInt_MIDI_MAX + 0.5F);
	return m < 0 ? 0 : (m > DmInt_MIDI_MAX ? DmInt_MIDI_MAX : m);
}

void DmSynth_init(DmSynth* slf, uint32_t sample_rate) {
	if (slf == NULL) {
		return;
	}

	memset(slf, 0, sizeof *slf);

	slf->rate = sample_rate;
	slf->volume = 1;

	DmSynthFontArray_init(&slf->fonts);
	DmSynthPatchArray_init(&slf->patches);
}

void DmSynth_free(DmSynth* slf) {
	if (slf == NULL) {
		return;
	}

	Dm_free(slf->channels);
	DmSynthFontArray_free(&slf->fonts);
	DmSynthPatchArray_free(&slf->patches);
}

// Not upstream: the controllers belong to the channel, not the instrument, so the channel keeps them
static void DmSynth_setControl(DmSynthChannel* chan, int control, int value) {
	if (control == DmInt_MIDI_CC_VOLUME) {
		chan->volume = value;
	} else if (control == DmInt_MIDI_CC_EXPRESSION) {
		chan->expression = value;
	} else if (control == DmInt_MIDI_CC_PAN) {
		chan->pan = value;
	}

	tsf_channel_midi_control(chan->font->syn, chan->channel, control, value);
}

static void DmSynth_setPitch(DmSynthChannel* chan, int pitch) {
	chan->pitch = pitch;
	tsf_channel_set_pitchwheel(chan->font->syn, chan->channel, pitch);
}

void DmSynth_reset(DmSynth* slf) {
	if (slf == NULL) {
		return;
	}

	for (uint32_t i = 0; i < slf->channels_len; ++i) {
		DmSynthChannel* chan = &slf->channels[i];
		if (chan->font == NULL) {
			continue;
		}

		// Not upstream: the same controller path the values were set through, so volume and expression stay a product
		DmSynth_setControl(chan, DmInt_MIDI_CC_VOLUME, DmSynth_toMidi(chan->reset_volume));
		DmSynth_setControl(chan, DmInt_MIDI_CC_EXPRESSION, DmSynth_toMidi(chan->reset_expression));
		DmSynth_setControl(chan, DmInt_MIDI_CC_PAN, DmSynth_toMidi(chan->reset_pan));
		DmSynth_setPitch(chan, chan->reset_pitch);
	}
}

// Not upstream: DirectMusic's synthesizer knows an instrument by its number alone, whichever band brought it.
// LithTech downloads only the bands its control file names, and a segment need not say which file its band is in.
static DmDls* DmSynth_getCollection(DmSynth* slf, DmInstrument* ins) {
	if (slf->patches.length == 0) {
		return ins->dls;
	}

	for (size_t i = slf->patches.length; i > 0; --i) {
		if (slf->patches.data[i - 1].patch == ins->patch) {
			return slf->patches.data[i - 1].dls;
		}
	}

	return NULL;
}

DmResult DmSynth_addInstruments(DmSynth* slf, DmBand* band) {
	for (size_t i = 0; i < band->instruments_len; ++i) {
		if (band->instruments[i].dls == NULL) {
			continue;
		}

		DmSynthPatch patch;
		patch.patch = band->instruments[i].patch;
		patch.dls = band->instruments[i].dls;

		DmResult rv = DmSynthPatchArray_add(&slf->patches, patch);
		if (rv != DmResult_SUCCESS) {
			return rv;
		}
	}

	return DmResult_SUCCESS;
}

static DmSynthFont* DmSynth_getFont(DmSynth* slf, DmDls* dls) {
	for (size_t i = 0; i < slf->fonts.length; ++i) {
		if (slf->fonts.data[i].dls == dls) {
			return &slf->fonts.data[i];
		}
	}

	return NULL;
}

static DmResult DmSynth_updateFonts(DmSynth* slf, DmBand* band) {
	for (size_t i = 0; i < band->instruments_len; ++i) {
		DmDls* dls = DmSynth_getCollection(slf, &band->instruments[i]);
		if (dls == NULL) {
			continue;
		}

		DmSynthFont* fnt = DmSynth_getFont(slf, dls);

		// The instrument font does not yet exist. Create it anew!
		if (fnt == NULL) {
			DmSynthFont new_fnt;
			new_fnt.dls = dls;

			DmResult rv = DmResult_SUCCESS;
			rv = DmSynth_createTsfForDls(dls, &new_fnt.syn);
			if (rv != DmResult_SUCCESS) {
				continue;
			}

			tsf_set_output(new_fnt.syn, TSF_STEREO_INTERLEAVED, (int) slf->rate, 0);
			tsf_set_volume(new_fnt.syn, slf->volume);

			if (slf->channels_len > 0) {
				// If we add an element to the font array, we need to adjust the cached fonts for each channel,
				// since a resize might re-allocate the array and thus break existing references to the old array.
				DmSynthFont* old = slf->fonts.data;
				rv = DmSynthFontArray_add(&slf->fonts, new_fnt);

				if (rv != DmResult_SUCCESS) {
					return rv;
				}

				// This is the offset between the old and new arrays; we need to add it to the old references
				// to bring them back into scope.
				size_t offset = slf->fonts.data - old;
				for (size_t r = 0; r < slf->channels_len; ++r) {
					if (slf->channels[r].font != NULL) {
						slf->channels[r].font += offset;
					}
				}
			} else {
				rv = DmSynthFontArray_add(&slf->fonts, new_fnt);
			}

			if (rv != DmResult_SUCCESS) {
				return rv;
			}
		}
	}

	return DmResult_SUCCESS;
}

// See https://documentation.help/DirectMusic/usingbands.htm
static DmResult DmSynth_assignInstrumentChannels(DmSynth* slf, DmBand* band) {
	// Calculate the number of required performance channels
	size_t channel_count = 0;
	for (size_t i = 0; i < band->instruments_len; ++i) {
		channel_count = max_usize(band->instruments[i].channel, channel_count);
	}
	channel_count += 1;

	// Increase the size of the channel array (if required)
	if (channel_count > slf->channels_len) {
		DmSynthChannel* new_channels = Dm_alloc(sizeof(DmSynthChannel) * channel_count);
		if (new_channels == NULL) {
			return DmResult_MEMORY_EXHAUSTED;
		}

		if (slf->channels != NULL) {
			memcpy(new_channels, slf->channels, sizeof(DmSynthChannel) * slf->channels_len);
			Dm_free(slf->channels);
		}

		slf->channels = new_channels;
		slf->channels_len = channel_count;
	}

	// Assign the instrument to each channel.
	// NOTE: We do not clear existing channels since that is what the band change spec requires.
	//       Essentially, existing channels stay as-is and only the channels from the new band
	//       are adjusted (if required).
	for (size_t i = 0; i < band->instruments_len; ++i) {
		DmInstrument* ins = &band->instruments[i];

		DmDls* dls = DmSynth_getCollection(slf, ins);
		if (dls == NULL && slf->patches.length == 0) {
			continue;
		}

		DmSynthChannel* chan = &slf->channels[ins->channel];

		// If this is the first time we're initializing the channel,
		// set the reset fields to the default values.
		if (chan->font == NULL) {
			chan->reset_volume = (float) DmInt_MIDI_VOLUME_DEFAULT / (float) DmInt_MIDI_MAX;
			chan->reset_expression = DmInt_VOLUME_MAX;
			chan->reset_pan = DmInt_PAN_CENTER;
			chan->reset_pitch = DmInt_PITCH_BEND_NEUTRAL;
			chan->volume = DmInt_MIDI_VOLUME_DEFAULT;
			chan->expression = DmInt_MIDI_MAX;
			chan->pan = DmInt_MIDI_MAX / 2 + 1;
			chan->pitch = DmInt_PITCH_BEND_NEUTRAL;
			chan->transpose = 0;
		}

		DmSynthFont* old = chan->font;
		DmSynthFont* fnt = DmSynth_getFont(slf, dls);
		chan->font = fnt;
		chan->channel = (int) ins->channel;

		// Not upstream: a channel starts at volume 100, as in MIDI and Microsoft's synthesizer.
		// Some instruments come without one.
		if (fnt != NULL && old != fnt) {
			DmSynth_setControl(chan, DmInt_MIDI_CC_VOLUME, chan->volume);
			DmSynth_setControl(chan, DmInt_MIDI_CC_EXPRESSION, chan->expression);
			DmSynth_setControl(chan, DmInt_MIDI_CC_PAN, chan->pan);
			DmSynth_setPitch(chan, chan->pitch);
		}

		if (fnt == NULL) {
			continue;
		}

		// Not upstream: a band's dwPatch is (drums << 31) | (MSB << 16) | (LSB << 8) | patch, and the preset
		// made from the DLS sits at bank (MSB << 8) | LSB, or 128 for a drum kit (see Dm_createHydra)
		uint32_t patch = ins->patch & 0x7FU;
		uint32_t bank = (ins->patch & 0x80000000U)
		    ? 128
		    : ((((ins->patch >> 16) & 0x7FU) << 8) | ((ins->patch >> 8) & 0x7FU));

		tsf_set_volume(fnt->syn, slf->volume);
		if (!tsf_channel_set_bank_preset(fnt->syn, (int) ins->channel, (int) bank, (int) patch)) {
			Dm_report(DmLogLevel_WARN, "DmSynth: No preset for bank %u patch %u on channel %u", bank, patch, ins->channel);
		}

		// Update the instrument's properties
		// Not upstream: through the MIDI controller path, so channel volume (CC7) and expression (CC11)
		// multiply as MIDI defines. See DmSynth_sendControl.
		if (ins->options & DmInstrument_VALID_PAN) {
			DmSynth_setControl(chan, DmInt_MIDI_CC_PAN, (int) ins->pan);
			chan->reset_pan = (float) ins->pan / (float) DmInt_MIDI_MAX;
		}

		if (ins->options & DmInstrument_VALID_VOLUME) {
			DmSynth_setControl(chan, DmInt_MIDI_CC_VOLUME, (int) ins->volume);
			chan->reset_volume = (float) ins->volume / (float) DmInt_MIDI_MAX;
		}

		if (ins->options & DmInstrument_VALID_TRANSPOSE) {
			chan->transpose = ins->transpose;
		}
	}

	return DmResult_SUCCESS;
}

// See https://documentation.help/DirectMusic/usingbands.htm
void DmSynth_sendBandUpdate(DmSynth* slf, DmBand* band) {
	if (slf == NULL || band == NULL) {
		return;
	}

	DmResult rv = DmSynth_updateFonts(slf, band);
	if (rv != DmResult_SUCCESS) {
		Dm_free(slf->channels);
		slf->channels = NULL;
		slf->channels_len = 0;
		return;
	}

	rv = DmSynth_assignInstrumentChannels(slf, band);
	if (rv != DmResult_SUCCESS) {
		return;
	}
}

void DmSynth_sendControl(DmSynth* slf, uint32_t channel, uint8_t control, float value) {
	if (slf == NULL || channel >= slf->channels_len) {
		return;
	}

	DmSynthChannel* chan = &slf->channels[channel];
	if (chan->font == NULL) {
		return;
	}

	// Not upstream: everything goes through TinySoundFont's own controller handler, which keeps CC7 and CC11
	// apart and multiplies them. It also handles bank select, the RPN pitch bend range and the all notes off
	// and all sounds off messages, and ignores what it does not know.
	DmSynth_setControl(chan, (int) control, DmSynth_toMidi(value));
}

void DmSynth_sendControlReset(DmSynth* slf, uint32_t channel, uint8_t control, float reset) {
	if (slf == NULL || channel >= slf->channels_len) {
		return;
	}

	DmSynthChannel* chan = &slf->channels[channel];
	if (chan->font == NULL) {
		return;
	}

	if (control == DmInt_MIDI_CC_VOLUME) {
		chan->reset_volume = reset;
	} else if (control == DmInt_MIDI_CC_EXPRESSION) {
		chan->reset_expression = reset;
	} else if (control == DmInt_MIDI_CC_PAN) {
		chan->reset_pan = reset;
	}
}

void DmSynth_sendPitchBend(DmSynth* slf, uint32_t channel, int bend) {
	if (slf == NULL || channel >= slf->channels_len) {
		return;
	}

	DmSynthChannel* chan = &slf->channels[channel];
	if (chan->font == NULL) {
		return;
	}

	DmSynth_setPitch(chan, bend);
}

void DmSynth_sendPitchBendReset(DmSynth* slf, uint32_t channel, int reset) {
	if (slf == NULL || channel >= slf->channels_len) {
		return;
	}

	DmSynthChannel* chan = &slf->channels[channel];
	if (chan->font == NULL) {
		return;
	}

	chan->reset_pitch = reset;
}

void DmSynth_sendNoteOn(DmSynth* slf, uint32_t channel, uint8_t note, uint8_t velocity) {
	if (slf == NULL || channel >= slf->channels_len) {
		return;
	}

	DmSynthChannel* chan = &slf->channels[channel];
	if (chan->font == NULL) {
		return;
	}

	if (slf->channel_limit != 0 && channel >= slf->channel_limit) {
		return;
	}

	chan->keys[note & 127] = (uint8_t) (note + chan->transpose);

	bool res =
	    tsf_channel_note_on(chan->font->syn, chan->channel, note + chan->transpose, (float) velocity / DmInt_MIDI_MAX);
	if (!res) {
		Dm_report(DmLogLevel_ERROR, "DmSynth: DmSynth_sendNoteOn encountered an error.");
	}
}

void DmSynth_sendNoteOff(DmSynth* slf, uint32_t channel, uint8_t note) {
	if (slf == NULL || channel >= slf->channels_len) {
		return;
	}

	// Not upstream: the note may have been started with the instrument of the band before
	DmSynthChannel* chan = &slf->channels[channel];
	for (size_t i = 0; i < slf->fonts.length; ++i) {
		tsf_channel_note_off(slf->fonts.data[i].syn, (int) channel, chan->keys[note & 127]);
	}
}

void DmSynth_sendNoteOffAll(DmSynth* slf, uint32_t channel) {
	if (slf == NULL || channel >= slf->channels_len) {
		return;
	}

	for (size_t i = 0; i < slf->fonts.length; ++i) {
		tsf_channel_note_off_all(slf->fonts.data[i].syn, (int) channel);
	}
}

void DmSynth_sendNoteOffEverything(DmSynth* slf) {
	if (slf == NULL) {
		return;
	}

	for (uint32_t i = 0; i < slf->channels_len; ++i) {
		DmSynth_sendNoteOffAll(slf, i);
	}
}

void DmSynth_setVolume(DmSynth* slf, float vol) {
	if (slf == NULL) {
		return;
	}

	slf->volume = vol;
	for (size_t i = 0; i < slf->fonts.length; ++i) {
		tsf_set_volume(slf->fonts.data[i].syn, vol);
	}
}

size_t DmSynth_render(DmSynth* slf, void* buf, size_t len, DmRenderOptions fmt) {
	int channels = (fmt & DmRender_STEREO) ? 2 : 1;
	for (size_t i = 0; i < slf->fonts.length; ++i) {
		DmSynthFont* fnt = &slf->fonts.data[i];

		if (fmt & DmRender_STEREO) {
			fnt->syn->outputmode = TSF_STEREO_INTERLEAVED;
		} else {
			fnt->syn->outputmode = TSF_MONO;
		}

		if (fmt & DmRender_FLOAT) {
			tsf_render_float(fnt->syn, buf, (int) len / channels, i != 0, 1);
		} else {
			tsf_render_short(fnt->syn, buf, (int) len / channels, i != 0, 1);
		}
	}

	return fmt & DmRender_FLOAT ? len * 4 : len * 2;
}
