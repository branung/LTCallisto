// FolderAudio.cpp: implementation of the CFolderAudio class.
//
//////////////////////////////////////////////////////////////////////
#include "Stdafx.h"
#include "FolderAudio.h"
#include "FolderMgr.h"
#include "FolderCommands.h"
#include "ClientRes.h"

#include "GameClientShell.h"
#include "GameSettings.h"

#define MUSIC_MIN_VOL		-5000
#define MUSIC_MAX_VOL		5000
#define MUSIC_SLIDER_INC	500
#define MUSIC_DEFAULT_VOL	((MUSIC_MAX_VOL - MUSIC_MIN_VOL) / 2)

#define SOUND_MIN_VOL		0
#define SOUND_MAX_VOL		100
#define SOUND_SLIDER_INC	10
#define	SOUND_DEFAULT_VOL	75

namespace
{
	int kGap = 0;
	int kWidth = 0;

	// Six reverb levels like the original launcher's, in percent of the room's own strength. The default is the middle one of the five that can be heard
	const int kReverbLevels[] = { 0, 10, 20, 30, 60, 100 };
	const int kNumReverbLevels = sizeof(kReverbLevels) / sizeof(kReverbLevels[0]);
}

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CFolderAudio::CFolderAudio()
{
    m_bSoundOn=LTFALSE;
    m_bMusicOn=LTFALSE;
	m_nSoundVolume=SOUND_DEFAULT_VOL;
	m_nMusicVolume=MUSIC_DEFAULT_VOL;
    m_bSoundQuality=LTFALSE;
    m_bOldSoundQuality = LTFALSE;
	m_b3DSound = LTFALSE;
	m_nReverbLevel = 30;
	m_nOldReverbLevel = 30;

    m_pSoundVolumeCtrl=LTNULL;
    m_pMusicVolumeCtrl=LTNULL;
    m_pSoundQualityCtrl=LTNULL;
	m_p3DSoundCtrl=LTNULL;
	m_pReverbCtrl=LTNULL;

}

CFolderAudio::~CFolderAudio()
{

}

// Build the folder
LTBOOL CFolderAudio::Build()
{

	CreateTitle(IDS_TITLE_SOUND);

	if (g_pLayoutMgr->HasCustomValue(FOLDER_ID_AUDIO,"ColumnWidth"))
		kGap = g_pLayoutMgr->GetFolderCustomInt(FOLDER_ID_AUDIO,"ColumnWidth");
	if (g_pLayoutMgr->HasCustomValue(FOLDER_ID_AUDIO,"SliderWidth"))
		kWidth = g_pLayoutMgr->GetFolderCustomInt(FOLDER_ID_AUDIO,"SliderWidth");

	uint32 dwAdvancedOptions = g_pInterfaceMgr->GetAdvancedOptions();

//	CToggleCtrl* pToggle = AddToggle(IDS_SOUND_FX, IDS_HELP_SOUNDFX, kGap, &m_bSoundOn);

	m_pSoundVolumeCtrl=AddSlider(IDS_SOUND_FXVOL, IDS_HELP_SOUNDVOL, kGap, kWidth, &m_nSoundVolume);
	m_pSoundVolumeCtrl->Enable( (dwAdvancedOptions & AO_SOUND) );

	m_pSoundQualityCtrl=AddToggle(IDS_SOUND_QUALITY, IDS_HELP_SOUNDQUAL, kGap, &m_bSoundQuality);
	m_pSoundQualityCtrl->SetOnString(IDS_SOUND_HIGH);
	m_pSoundQualityCtrl->SetOffString(IDS_SOUND_LOW);
	m_pSoundQualityCtrl->Enable( (dwAdvancedOptions & AO_SOUND) );

	m_p3DSoundCtrl=AddToggle(IDS_SOUND_3D, IDS_HELP_SOUND_3D, kGap, &m_b3DSound);
	m_p3DSoundCtrl->SetOnString(IDS_ON);
	m_p3DSoundCtrl->SetOffString(IDS_OFF);
	m_p3DSoundCtrl->Enable( (dwAdvancedOptions & AO_SOUND) );

	m_pReverbCtrl=AddSlider(IDS_SOUND_REVERB, IDS_HELP_SOUND_REVERB, kGap, kWidth, &m_nReverbLevel);
	m_pReverbCtrl->SetSliderRange(kReverbLevels[0], kReverbLevels[kNumReverbLevels - 1]);
	m_pReverbCtrl->SetSliderStops(kReverbLevels, kNumReverbLevels);
	m_pReverbCtrl->SetShowDisabledPos(LTTRUE);

	// The page's layout is for three rows, so the two added ones move it up by half their height
	m_PageRect.top = g_pLayoutMgr->GetFolderPageRect(FOLDER_ID_AUDIO).top - (m_p3DSoundCtrl->GetHeight() + m_pReverbCtrl->GetHeight()) / 2 - m_nItemSpacing;

//	pToggle = AddToggle(IDS_SOUND_MUSICENABLED, IDS_HELP_MUSIC, kGap, &m_bMusicOn);

	m_pMusicVolumeCtrl = AddSlider(IDS_SOUND_MUSICVOL, IDS_HELP_MUSICVOL, kGap, kWidth, &m_nMusicVolume);
	m_pMusicVolumeCtrl->Enable( (dwAdvancedOptions & AO_MUSIC) );

	if ( m_pSoundVolumeCtrl )
	{
		m_pSoundVolumeCtrl->SetSliderRange(SOUND_MIN_VOL, SOUND_MAX_VOL);
		m_pSoundVolumeCtrl->SetSliderIncrement(SOUND_SLIDER_INC);
	}
	if ( m_pMusicVolumeCtrl )
	{
		m_pMusicVolumeCtrl->SetSliderRange(MUSIC_MIN_VOL, MUSIC_MAX_VOL);
		m_pMusicVolumeCtrl->SetSliderIncrement(MUSIC_SLIDER_INC);
	}

	// Load the sound settings
	LoadSoundSettings();
	// Enable/Disable the volume controls based on m_bSoundOn and m_bMusicOn
	//EnableDisableControls();

	// Make sure to call the base class
	if (! CBaseFolder::Build()) return LTFALSE;

	UseBack(LTTRUE,LTTRUE);
	return LTTRUE;
}

uint32 CFolderAudio::OnCommand(uint32 dwCommand, uint32 dwParam1, uint32 dwParam2)
{
	return CBaseFolder::OnCommand(dwCommand,dwParam1,dwParam2);
};

// Enable/Disable the volume controls based on m_bSoundOn and m_bMusicOn
void CFolderAudio::EnableDisableControls()
{
	if ( !m_bSoundOn )
	{
		if ( m_pSoundVolumeCtrl )
		{
            m_pSoundVolumeCtrl->Enable(LTFALSE);
            m_pSoundQualityCtrl->Enable(LTFALSE);
		}
	}
	else
	{
		if ( m_pSoundVolumeCtrl )
		{
            m_pSoundVolumeCtrl->Enable(LTTRUE);
            m_pSoundQualityCtrl->Enable(LTTRUE);
		}
	}

	if ( !m_bMusicOn )
	{
		if ( m_pMusicVolumeCtrl )
		{
            m_pMusicVolumeCtrl->Enable(LTFALSE);
		}
	}
	else
	{
		if ( m_pMusicVolumeCtrl )
		{
            m_pMusicVolumeCtrl->Enable(LTTRUE);
		}
	}
}

void CFolderAudio::OnFocus(LTBOOL bFocus)
{
	if (bFocus)
	{
		LoadSoundSettings();
	}
	else
	{
		SaveSoundSettings();
	}
	CBaseFolder::OnFocus(bFocus);
}


// Load the sound settings
void CFolderAudio::LoadSoundSettings()
{
	CGameSettings *pSettings = g_pInterfaceMgr->GetSettings();
	m_nSoundVolume = (int)pSettings->GetFloatVar("soundvolume");
	m_nMusicVolume = (int)pSettings->GetFloatVar("musicvolume");

	// m_bOldSoundOn = m_bSoundOn = (m_nSoundVolume != SOUND_MIN_VOL);
	m_bOldSoundOn = m_bSoundOn = (LTBOOL)pSettings->GetFloatVar("soundenable");

	m_bOldMusicOn = m_bMusicOn = (m_nMusicVolume != MUSIC_MIN_VOL);
	m_bOldSoundQuality = m_bSoundQuality = pSettings->GetBoolVar("sound16bit");

	m_b3DSound = g_pGameClientShell->Is3DSoundOn();

	// The nearest of the six, because autoexec.cfg can hold any level
	const int nLevel = (int)(LTCLAMP(g_pGameClientShell->GetReverbLevel(), 0.0f, 2.0f) * 100.0f + 0.5f);
	m_nReverbLevel = kReverbLevels[0];
	for (int i = 1; i < kNumReverbLevels; i++)
	{
		if (abs(kReverbLevels[i] - nLevel) < abs(m_nReverbLevel - nLevel))
			m_nReverbLevel = kReverbLevels[i];
	}
	m_nOldReverbLevel = m_nReverbLevel;
    UpdateData(LTFALSE);

}

// Save the sound settings
void CFolderAudio::SaveSoundSettings()
{
    UpdateData(LTTRUE);
	CGameSettings *pSettings = g_pInterfaceMgr->GetSettings();

	// m_bSoundOn = (m_nSoundVolume != SOUND_MIN_VOL);
	// pSettings->SetBoolVar("soundenable", m_bSoundOn);
	// Turning off the sound is more efficient however, lip-syncing
	// and subtitles won't work...so, we'll leave it on and just
	// live with it...
	m_bSoundOn = (LTBOOL)pSettings->GetFloatVar("soundenable");
	
	pSettings->SetFloatVar("soundvolume",(float)m_nSoundVolume);
	pSettings->ImplementSoundVolume();

	if (m_bOldSoundOn != m_bSoundOn)
	{
		m_bOldSoundOn = m_bSoundOn;
	}

	m_bMusicOn = (m_nMusicVolume != MUSIC_MIN_VOL);
	pSettings->SetBoolVar("MusicEnable",m_bMusicOn);
	if (m_bOldMusicOn != m_bMusicOn)
	{
		pSettings->ImplementMusicSource();
		m_bOldMusicOn = m_bMusicOn;
	}
	pSettings->SetFloatVar("musicvolume",(float)m_nMusicVolume);
	pSettings->ImplementMusicVolume();




	pSettings->SetBoolVar("sound16bit",m_bSoundQuality);

	if (m_bSoundQuality != m_bOldSoundQuality)
	{
		pSettings->ImplementSoundQuality();
		m_bOldSoundQuality = m_bSoundQuality;
	}

	g_pGameClientShell->Set3DSound(m_b3DSound);

	if (m_nReverbLevel != m_nOldReverbLevel)
	{
		g_pGameClientShell->SetReverbLevel((LTFLOAT)m_nReverbLevel / 100.0f);
		m_nOldReverbLevel = m_nReverbLevel;
	}

	// Enable/Disable the volume controls based on m_bSoundOn and m_bMusicOn
	//EnableDisableControls();
}



// The reverb row works only while the sound driver plays 3D sound with reverb, which changes when the sound restarts
LTBOOL CFolderAudio::Render(HSURFACE hDestSurf)
{
	m_pReverbCtrl->Enable(g_pGameClientShell->Is3DSoundOn() && g_pGameClientShell->HasReverb());
	return CBaseFolder::Render(hDestSurf);
}

// Override the left and right controls so that the volumes can be changed
LTBOOL CFolderAudio::OnLeft()
{
    LTBOOL handled = CBaseFolder::OnLeft();

	if (handled)
		SaveSoundSettings();
	return handled;
}

LTBOOL CFolderAudio::OnRight()
{
    LTBOOL handled = CBaseFolder::OnRight();

	if (handled)
		SaveSoundSettings();
	return handled;
}


LTBOOL CFolderAudio::OnEnter()
{
    LTBOOL handled = CBaseFolder::OnEnter();

	if (handled)
		SaveSoundSettings();
	return handled;
}

LTBOOL CFolderAudio::OnLButtonUp(int x, int y)
{
    LTBOOL handled = CBaseFolder::OnLButtonUp(x, y);

	if (handled)
		SaveSoundSettings();
	return handled;
}
