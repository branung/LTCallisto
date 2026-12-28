// The client shell's second unit: OnPlaySound, OnMessage, FlashScreen, the world loader
// and the weapon, container and screen flash helpers

#include "SoundTypes.h"
#include "GameClientShell_dh.h"
#include "ContainerCodes.h"
#include "GameSettings_dh.h"

// Die Hard's visible user flag
#undef USRFLG_VISIBLE
#define USRFLG_VISIBLE (1<<16)

void CGameClientShell::OnPlaySound(PlaySoundInfo *pPlaySoundInfo)
{
	if (g_DHGameSettings.m_nSoundFiltering)
	{
		m_p33d68->OnPlaySound(pPlaySoundInfo);
	}
}

// ----------------------------------------------------------------------- //
// What OnMessage reaches outside the class
// ----------------------------------------------------------------------- //

#include "WeaponMgr_dh.h"

extern int		g_nDieHardMusicOn;	// set around the music helpers
extern int		g_nDieHardStartRender;
extern int		g_nDieHardForceMove;
class CDHNodeOutline; extern CDHNodeOutline*	g_pDHNodeOutline;
class CDHPushTable; extern CDHPushTable*	g_pDHPushTable;
extern int		g_nDieHardNoGame;

void	DieHard_SetStartRender(int n);
void	DieHard_SetOutlineObject(HOBJECT hObj);
void	DieHard_SetPlayerPos(LTVector* pPos, float fA, float fB);
LTBOOL	DieHard_IsServerMenuVisible();	// MSVC's names carry the return type


// The chat box
#include "Radio_dh.h"
extern CDHRadio g_DieHardRadio;


// A sound's volume
typedef void (*DHSetSoundVolumeFn)(HLTSOUND hSound, int nVolume);

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CGameClientShell::OnMessage
//
//	PURPOSE:	The server's messages. The ids are Die Hard's own.
//
// ----------------------------------------------------------------------- //

void CGameClientShell::OnMessage(uint8 messageID, HMESSAGEREAD hMessage)
{
	switch (messageID)
	{
		case 0x67:	// the player's stats (NOLF's MID_PLAYER_INFOCHANGE, its IC_ ids)
		{
			uint8 nThing	= g_pLTClient->ReadFromMessageByte(hMessage);
			uint8 nType1	= g_pLTClient->ReadFromMessageByte(hMessage);
			uint8 nType2	= g_pLTClient->ReadFromMessageByte(hMessage);
			uint32 dwAmount	= g_pLTClient->ReadFromMessageDWord(hMessage);
			LTBOOL bNewSlot	= g_pLTClient->ReadFromMessageByte(hMessage);

			switch (nThing)
			{
				case 2:
					m_PlayerStats.UpdateHealth(dwAmount);
				break;

				case 0x11:
					m_PlayerStats.UpdateAmmo(nType1, nType2, dwAmount, LTTRUE, LTFALSE);
				break;

				case 4:
					m_PlayerStats.UpdateAmmo(nType1, nType2, dwAmount, LTFALSE, LTTRUE);
				break;

				case 5:
					m_PlayerStats.UpdateAmmo(nType1, nType2, dwAmount, LTTRUE, LTTRUE);
					if (bNewSlot)
					{
						m_PlayerStats.AddWeaponSlot(nType1);
					}
				break;

				case 0xc:
					m_PlayerStats.DropInventory();
				break;

				case 0x13:
					m_PlayerStats.UpdateStamina(dwAmount);
				break;

				case 0x14:
					m_PlayerStats.UpdateMorale(dwAmount);
				break;
			}
		}
		break;

		case 0x6f:	// the game is over
		{
			if (g_pLTClient->ReadFromMessageByte(hMessage))
			{
				m_InterfaceMgr.ShowSplash("Interface\\Menu\\Textures\\game_over.pcx", 2.0f);
			}

			ClearScreenTint();
			g_DHGameSettings.m_nGameState = 5;
			m_InterfaceMgr.m_MenuMgr.SetVisible(LTTRUE);
			m_InterfaceMgr.m_MenuMgr.Toggle(LTFALSE);
		}
		break;

		case 0x74:
			UnpackClientSaveMsg(hMessage);
		break;

		case 0x82:	// NOLF's MID_WEAPON_CHANGE
			ChangeWeapon(hMessage);
		break;

		case 0x89:	// a world and a start point
		{
			HSTRING hWorld = g_pLTClient->ReadFromMessageHString(hMessage);
			char* szWorld = g_pLTClient->GetStringData(hWorld);
			HSTRING hStart = g_pLTClient->ReadFromMessageHString(hMessage);
			char* szStart = g_pLTClient->GetStringData(hStart);
			LoadWorld(szWorld, szStart, g_DHGameSettings.m_nDifficulty, 0);
		}
		break;

		case 0x8d:	// the player has died (CPlayerObj::DH_SendPlayerDied)
		{
			EndZoom();

			if (g_pLTClient->ReadFromMessageByte(hMessage))
			{
				m_334.SetDefaultAnimation();
			}

			m_WeaponModel.Disable(LTTRUE);
			g_DHGameSettings.m_nGameState = 4;
			m_InterfaceMgr.m_MenuMgr.SetMenu(6);
		}
		break;

		case 0x99:	// NOLF's MID_MUSIC
		{
			if (m_Music.IsInitialized() && g_nDieHardMusicOn)
			{
				m_Music.ProcessMusicMessage(hMessage);
			}
		}
		break;

		case 0xb5:
		{
			HSTRING hStr = g_pLTClient->ReadFromMessageHString(hMessage);
			char* szName = LTNULL;
			if (hStr)
			{
				szName = g_pLTClient->GetStringData(hStr);
			}

			g_pDHSaveMgr->AutoSave(m_szWorldName, szName);
			SaveGame(g_pDHSaveMgr->m_pCur);

			if (hStr)
			{
				g_pLTClient->FreeString(hStr);
			}
		}
		break;

		case 0xd0:	// the looping fire sound
		{
			switch (g_pLTClient->ReadFromMessageByte(hMessage))
			{
				case 1:
				{
					uint8 nA = g_pLTClient->ReadFromMessageByte(hMessage);
					uint8 nB = g_pLTClient->ReadFromMessageByte(hMessage);
					m_InterfaceMgr.m_Hud.m_nCursor = nA;
					m_InterfaceMgr.m_Hud.m_nCursorSel = nB;
				}
				break;

				case 4:
				{
					switch (g_pLTClient->ReadFromMessageByte(hMessage))
					{
						case 0:
						{
							if (m_n33d7c)
							{
								g_pLTClient->KillSound((HLTSOUND)m_n33d7c);
								m_n33d7c = 0;
							}

							float fVolume = g_pLTClient->ReadFromMessageFloat(hMessage);

							PlaySoundInfo psi;
							PLAYSOUNDINFO_INIT(psi);
							psi.m_dwFlags = PLAYSOUND_LOOP | PLAYSOUND_GETHANDLE | PLAYSOUND_CTRL_VOL;
							strcpy(psi.m_szSoundName, "Sound\\Ambient\\fire.wav");
							psi.m_nPriority = 0;
							psi.m_fOuterRadius = 350.0f;
							psi.m_fInnerRadius = 350.0f;
							psi.m_nVolume = (uint8)(fVolume * 100.0f + 0.5f);
							psi.m_hObject = LTNULL;
							m_n33d7c = (intptr_t)g_pClientSoundMgr->PlaySound(&psi);
						}
						break;

						case 1:
						{
							g_pLTClient->KillSound((HLTSOUND)m_n33d7c);
							m_n33d7c = 0;
						}
						break;

						case 2:
						{
							if (m_n33d7c)
							{
								float fVolume = g_pLTClient->ReadFromMessageFloat(hMessage);
								((DHSetSoundVolumeFn)g_pLTClient->SetSoundInstanceVolume)((HLTSOUND)m_n33d7c, (int)(fVolume * 100.0f + 0.5f));
							}
						}
						break;
					}
				}
				break;
			}
		}
		break;

		case 0xd2:	// the interface's messages
		{
			switch (g_pLTClient->ReadFromMessageByte(hMessage))
			{
				case 2:
					m_InterfaceMgr.HandleTextMsg(hMessage);
				break;

				case 5:
				{
					if (g_DHGameSettings.m_bShowSubtitles)
					{
						m_InterfaceMgr.HandleTextMsg2(hMessage);
					}
				}
				break;

				case 0xe:	// a console command
				{
					HSTRING hStr = g_pLTClient->ReadFromMessageHString(hMessage);
					char* szCommand = g_pLTClient->GetStringData(hStr);
					g_pLTClient->RunConsoleString(szCommand);
					g_pLTClient->FreeString(hStr);
				}
				break;

				case 0xf:
					m_InterfaceMgr.HandleMenuMsg(hMessage);
				break;

				case 0x10:
				{
					uint8 nWhich = g_pLTClient->ReadFromMessageByte(hMessage);
					if (nWhich)
					{
						if (nWhich == 1)
						{
							g_DieHardRadio.EndCBRadio();
						}
						else if (nWhich == 2)
						{
							g_DieHardRadio.StartCBRadio();
						}
					}

					m_InterfaceMgr.m_Hud.m_bChatWindow = DieHard_IsServerMenuVisible();
				}
				break;

				case 0x11:
		// The level script's StartRender, which lets the world, the HUD and the menu key run
				{
					int nRender = g_pLTClient->ReadFromMessageByte(hMessage);
					DieHard_SetStartRender(nRender);
				}
				break;

				case 0x13:
					m_InterfaceMgr.UpdateTexts();
				break;

				case 0x14:
				{
					switch (g_pLTClient->ReadFromMessageByte(hMessage))
					{
						case 0:
							m_n164 = !m_n164;
						break;

						case 1:
							m_n164 = LTFALSE;
						break;

						case 2:
							m_n164 = LTTRUE;
						break;
					}
				}
				break;

				case 0x15:	// an item for the mission record
				{
					uint8 nItem = g_pLTClient->ReadFromMessageByte(hMessage);
					uint32 dwCount = g_pLTClient->ReadFromMessageDWord(hMessage);

					switch (nItem)
					{
						case 1:
						{
							WEAPON* pWeapon = m_WeaponMgr.GetWeapon("92F");
							if (pWeapon) m_MissionData.AddWeapon(pWeapon->nId);
							AMMO* pAmmo = m_WeaponMgr.GetAmmo("9mm");
							if (pAmmo) m_MissionData.AddAmmo(pAmmo->nId, dwCount);
						}
						break;

						case 2:
						{
							WEAPON* pWeapon = m_WeaponMgr.GetWeapon("MP5");
							if (pWeapon) m_MissionData.AddWeapon(pWeapon->nId);
							AMMO* pAmmo = m_WeaponMgr.GetAmmo("9mm");
							if (pAmmo) m_MissionData.AddAmmo(pAmmo->nId, dwCount);
						}
						break;

						case 3:
						{
							WEAPON* pWeapon = m_WeaponMgr.GetWeapon("M16");
							if (pWeapon) m_MissionData.AddWeapon(pWeapon->nId);
							AMMO* pAmmo = m_WeaponMgr.GetAmmo("5.56mm");
							if (pAmmo) m_MissionData.AddAmmo(pAmmo->nId, dwCount);
						}
						break;

						case 4:
						{
							WEAPON* pWeapon = m_WeaponMgr.GetWeapon("AUG");
							if (pWeapon) m_MissionData.AddWeapon(pWeapon->nId);
							AMMO* pAmmo = m_WeaponMgr.GetAmmo("5.56mm");
							if (pAmmo) m_MissionData.AddAmmo(pAmmo->nId, dwCount);
						}
						break;

						case 5:
						{
							WEAPON* pWeapon = m_WeaponMgr.GetWeapon("M60");
							if (pWeapon) m_MissionData.AddWeapon(pWeapon->nId);
							AMMO* pAmmo = m_WeaponMgr.GetAmmo("7.62mm");
							if (pAmmo) m_MissionData.AddAmmo(pAmmo->nId, dwCount);
						}
						break;

						case 6:
						{
							WEAPON* pWeapon = m_WeaponMgr.GetWeapon("FLASHBANG");
							if (pWeapon) m_MissionData.AddWeapon(pWeapon->nId);
						}
						break;

						case 7:
						{
							WEAPON* pWeapon = m_WeaponMgr.GetWeapon("CLIPPERS");
							if (pWeapon) m_MissionData.AddWeapon(pWeapon->nId);
						}
						break;

						case 8:
						{
							WEAPON* pWeapon = m_WeaponMgr.GetWeapon("AXE");
							if (pWeapon) m_MissionData.AddWeapon(pWeapon->nId);
						}
						break;

						case 9:
						{
							WEAPON* pWeapon = m_WeaponMgr.GetWeapon("FIRE EXTINGUISHER");
							if (pWeapon) m_MissionData.AddWeapon(pWeapon->nId);
						}
						break;

						case 10:
						{
							WEAPON* pWeapon = m_WeaponMgr.GetWeapon("ZIPPO");
							if (pWeapon) m_MissionData.AddWeapon(pWeapon->nId);
						}
						break;

						case 11:
						{
							WEAPON* pWeapon = m_WeaponMgr.GetWeapon("BADGE");
							if (pWeapon) m_MissionData.AddWeapon(pWeapon->nId);
						}
						break;

						case 12:
						{
							WEAPON* pWeapon = m_WeaponMgr.GetWeapon("RADIO");
							if (pWeapon) m_MissionData.AddWeapon(pWeapon->nId);
						}
						break;
					}

					m_PlayerStats.Setup(&m_MissionData, LTTRUE);

					HMESSAGEWRITE hWrite = g_pLTClient->StartMessage(0xb9);
					g_pGameClientShell->m_MissionData.WriteToMessage(hWrite);
					g_pLTClient->WriteToMessageByte(hWrite, 0);
					g_pLTClient->EndMessage(hWrite);
				}
				break;

				case 0x16:
					DieHard_SetOutlineObject(g_pLTClient->ReadFromMessageObject(hMessage));
				break;

				case 0x17:	// a splash screen
				{
					uint8 nType = g_pLTClient->ReadFromMessageByte(hMessage);
					HSTRING hStr = g_pLTClient->ReadFromMessageHString(hMessage);
					char* szSplash = g_pLTClient->GetStringData(hStr);

					if (nType == 2)
					{
						m_InterfaceMgr.ShowSplash(szSplash, 100000.0f);
					}
					else if (nType == 1)
					{
						m_InterfaceMgr.ShowSplash(LTNULL, 0.0f);
					}

					g_pLTClient->FreeString(hStr);
				}
				break;

				case 0x1a:
				{
					switch (g_pLTClient->ReadFromMessageByte(hMessage))
					{
						case 0:
						{
							LTVector vPos;
							g_pLTClient->ReadFromMessageVector(hMessage, &vPos);
							float fA = g_pLTClient->ReadFromMessageFloat(hMessage);
							float fB = g_pLTClient->ReadFromMessageFloat(hMessage);
							DieHard_SetPlayerPos(&vPos, fA, fB);
						}
						break;

						case 1:
							g_nDieHardForceMove = g_pLTClient->ReadFromMessageByte(hMessage);
						break;

						case 2:
						{
							int nObj = g_pLTClient->ReadFromMessageByte(hMessage);
							float fLength = g_pLTClient->ReadFromMessageFloat(hMessage);
							LTVector vAnchor;
							g_pLTClient->ReadFromMessageVector(hMessage, &vAnchor);
							float fData = g_pLTClient->ReadFromMessageFloat(hMessage);
							m_334.m_1d4.Start(&vAnchor, fLength, fData);
							m_334.m_1d4.SetObject((HOBJECT)(intptr_t)nObj);	// a byte, which SetObject tests as on or off
						}
						break;

						case 3:
						{
							int nLock = g_pLTClient->ReadFromMessageByte(hMessage);
							float fPitch = g_pLTClient->ReadFromMessageFloat(hMessage);
							m_568.SetPitchLock(nLock, fPitch);
						}
						break;
					}
				}
				break;

				case 0x1f:	// the script\'s "game end"
				{
					if (!g_pLTClient->ReadFromMessageByte(hMessage))
					{
						m_InterfaceMgr.UpdateTexts();
						g_pLTClient->PauseSounds();
						m_Music.ChangeIntensity(2, 2);
						g_nDieHardStartRender = 0;
						g_pDHNodeOutline = LTNULL;
						g_pDHPushTable = LTNULL;
						g_nDieHardNoGame = 1;
						m_InterfaceMgr.m_aTexts[0].Update();

						if (m_WeaponModel.m_bDisabled)
						{
							m_WeaponModel.Disable(LTFALSE);
						}

						g_DieHardRadio.Reset();
						m_InterfaceMgr.m_bLetterBox = 0;
						m_PlayerStats.Init();
						ClearScreenTint();
						m_2afbc.Clear();
						m_MissionData.Clear();
						EndZoom();
					}
				}
				break;

				case 0x20:
				{
					uint8 nWhich	= g_pLTClient->ReadFromMessageByte(hMessage);
					uint8 nA		= g_pLTClient->ReadFromMessageByte(hMessage);
					uint8 nB		= g_pLTClient->ReadFromMessageByte(hMessage);
					uint8 nC		= g_pLTClient->ReadFromMessageByte(hMessage);
					uint32 dwD		= g_pLTClient->ReadFromMessageDWord(hMessage);

					switch (nWhich)
					{
						case 0:
							g_DieHardRadio.Open(nA, nB, nC, dwD);
						break;

						case 1:
							g_DieHardRadio.Close();
						break;
					}
				}
				break;

				case 0x21:	// a bute file effect
				{
					uint8 nType = g_pLTClient->ReadFromMessageByte(hMessage);
					HSTRING hStr = g_pLTClient->ReadFromMessageHString(hMessage);
					char* szName = g_pLTClient->GetStringData(hStr);
					m_sfxMgr.CreateButeFX(nType, szName, hMessage);
					g_pLTClient->FreeString(hStr);
				}
				break;

				case 0x22:	// the sound environment
				{
					int nWhich = g_pLTClient->ReadFromMessageByte(hMessage);
					if (!nWhich)
					{
						m_p33d68->EnableEnvironment(g_pLTClient->ReadFromMessageByte(hMessage));
					}
					else
					{
						DHSOUNDENV env;
						env.f04 = g_pLTClient->ReadFromMessageFloat(hMessage);
						env.n08 = g_pLTClient->ReadFromMessageByte(hMessage);
						env.f0c = g_pLTClient->ReadFromMessageFloat(hMessage);
						env.f10 = g_pLTClient->ReadFromMessageFloat(hMessage);
						env.f14 = g_pLTClient->ReadFromMessageFloat(hMessage);
						m_p33d68->SetEnv(nWhich, &env);
					}
				}
				break;

				case 0x25:
					m_p33d68->ReadFilter(DH_MSG(hMessage));
				break;

				case 0x26:
					m_InterfaceMgr.m_Credits.HandleMessage(hMessage);
				break;
			}
		}
		break;

		case 0xd4:	// the settings
		{
			LTBOOL bApply = m_334.OnPhysicsUpdate(hMessage);
			m_568.SetPlayerObject(m_334.m_hObject);

			if (bApply)
			{
				g_DHGameSettings.Apply();
			}
		}
		break;

		case 0xd6:	// NOLF's MID_SERVERFORCEPOS
			m_334.OnServerForcePos(hMessage);
		break;

		case 0xd9:	// NOLF's MID_SHAKE_SCREEN
		{
			LTVector vShake;
			g_pLTClient->ReadFromMessageVector(hMessage, &vShake);
			m_568.ShakeScreen(vShake);
		}
		break;

		case 0xdb:	// look at a point
		{
			LTVector vPos;
			g_pLTClient->ReadFromMessageVector(hMessage, &vPos);
			m_568.StartLookAt(vPos);
			m_568.SetF18c(100.0f);
		}
		break;

		case 0xe7:	// NOLF's MID_SFX_MESSAGE
			m_sfxMgr.OnSFXMessage(hMessage);
		break;

		case 0xf6:
		{
			if (!g_pLTClient->ReadFromMessageByte(hMessage))
			{
		// The address of the server's bridge to its AI node and AI managers, low word first,
		// because those objects have another module's layout
				{
					unsigned long long qwLo = g_pLTClient->ReadFromMessageDWord(hMessage);
					unsigned long long qwHi = g_pLTClient->ReadFromMessageDWord(hMessage);
					g_pDHNodeOutline = (CDHNodeOutline*)(size_t)(qwLo | (qwHi << 32));
					g_pDHPushTable = (CDHPushTable*)(size_t)(qwLo | (qwHi << 32));
				}
			}
		}
		break;
	}
}


void CGameClientShell::PreLoadWorld(char *pWorldName)
{
	SAFE_STRCPY(m_szWorldName, pWorldName);
}

// Whether the render driver offers a mode of this size and depth
LTBOOL CGameClientShell::DH_HasRenderMode(uint32 nWidth, uint32 nHeight, uint32 nBitDepth)
{
	DHRMode* pMode = (DHRMode*)g_pLTClient->GetRenderModes();
	DHRMode* pModes = pMode;
	LTBOOL bFound;
	for (; pMode; pMode = pMode->m_pNext)
	{
		if (pMode->m_Width == nWidth && pMode->m_Height == nHeight && pMode->m_BitDepth == nBitDepth)
		{
			bFound = LTTRUE;
			goto Done;
		}
	}
	bFound = LTFALSE;
Done:

	g_pLTClient->RelinquishRenderModes((RMode*)pModes);
	return bFound;
}

extern int		g_nDieHardWorldLoading;			// set while a world loads
extern int		g_nDieHardLoadingSave;
extern float	g_fDieHardZippoKeyTime;
extern int		g_nDieHardPauseCount;
extern int		g_bDieHardCinematicStart;	// the level starts with a cinematic
extern CDHSoundFilterMgr* g_pDieHardSoundFilter;

// Stops the game as a load does and starts the world with the start point's name as the client data.
// A new game gives the player the badge, and outside map1 the 92F with 111 rounds of 9mm.
void CGameClientShell::LoadWorld(char* szWorld, char* szStartPoint, int nDifficulty, int nArg)
{
	uint32 nWidth, nHeight;

	g_nDieHardWorldLoading = 1;
	m_n2e0 = 0;
	ClearScreenTint();
	g_nDieHardLoadingSave = 0;
	g_fDieHardPrimaryKeyTime = 0.0f;
	g_fDieHardZippoKeyTime = 0.0f;
	g_pDieHardSoundFilter->ResetFilters();
	m_InterfaceMgr.m_Credits.Start(0, 0);
	m_2f990.Init();
	m_334.OnLoadWorld();
	m_n2dc = 1;
	ResetGlobalFog();

	m_InterfaceMgr.m_MenuMgr.SetVisible(LTFALSE);
	g_nDieHardPauseCount = 1;
	PauseGame(LTFALSE, LTFALSE);
	g_pLTClient->PauseSounds();
	m_Music.ChangeIntensity(0, 2);

	g_nDieHardStartRender = 0;
	g_pDHNodeOutline = LTNULL;
	g_pDHPushTable = LTNULL;
	g_nDieHardNoGame = 0;

	m_InterfaceMgr.m_aTexts[0].Update();

	if (m_WeaponModel.m_bDisabled)
	{
		m_WeaponModel.Disable(LTFALSE);
	}

	StartGameRequest request;

	g_DieHardGameInfo.m_nDifficulty = nDifficulty;
	strcpy(g_DieHardGameInfo.m_szWorld, szWorld);
	g_DieHardGameInfo.m_bNewGame			= nArg;
	g_DieHardGameInfo.m_pWeaponMgr			= g_pWeaponMgr;
	g_DieHardGameInfo.m_pFXButeMgr			= g_pFXButeMgr;
	g_DieHardGameInfo.m_pSurfaceMgr			= g_pSurfaceMgr;
	g_DieHardGameInfo.m_pPropTypeMgr		= g_pPropTypeMgr;
	g_DieHardGameInfo.m_pDebrisMgr			= g_pDebrisMgr;
	g_DieHardGameInfo.m_n94					= 0;
	g_DieHardGameInfo.m_pCharacterButeMgr	= g_pCharacterButeMgr;
	g_DieHardGameInfo.m_p8c					= LTNULL;
	g_DieHardGameInfo.m_p88					= LTNULL;
	g_DieHardGameInfo.m_p7c					= LTNULL;
	g_DieHardGameInfo.m_p70					= LTNULL;

	g_DieHardRadio.Reset();

	request.m_pGameInfo		= &g_DieHardGameInfo;
	request.m_GameInfoLen	= sizeof(DHGAMEINFO);
	request.m_Type			= STARTGAME_NORMAL;

	char szName[0x100];
	strcpy(request.m_WorldName, "worlds/");
	strcat(request.m_WorldName, szWorld);
	strcpy(szName, szWorld);

	request.m_pClientData	= szStartPoint;
	request.m_ClientDataLen	= strlen(szStartPoint) + 1;

	ClearScreenTint();
	m_2afbc.Clear();

	g_pLTClient->StartGame(&request);

	if (nArg)
	{
		m_MissionData.Clear();

		if (strcmp(szWorld, "map1"))
		{
			WEAPON* pWeapon = m_WeaponMgr.GetWeapon("92F");
			AMMO* pAmmo = m_WeaponMgr.GetAmmo("9mm");
			if (pAmmo)
			{
				m_MissionData.AddAmmo(pAmmo->nId, 111);
			}
			if (pWeapon)
			{
				m_MissionData.AddWeapon(pWeapon->nId);
			}
		}

		WEAPON* pBadge = m_WeaponMgr.GetWeapon("Badge");
		if (pBadge)
		{
			m_MissionData.AddWeapon(pBadge->nId);
		}

		m_PlayerStats.Setup(&m_MissionData, LTTRUE);
		m_PlayerStats.m_n40 = 1;
		m_334.m_dwDH14 = 1;
	}
	else
	{
		DH_FillMissionData();
	}

	m_InterfaceMgr.DH_GetLevelLoad()->Start(szWorld);
	g_bDieHardCinematicStart = m_InterfaceMgr.DH_GetLevelLoad()->m_pCurrent->bStartsCine;

	EndZoom();
	m_OverlayModel.Term();
	m_InterfaceMgr.m_Hud.SetMode(0);

	HSURFACE hScreen = g_pLTClient->GetScreenSurface();
	if (hScreen)
	{
		g_pLTClient->GetSurfaceDims(hScreen, &nWidth, &nHeight);
		m_InterfaceMgr.m_Hud.SetScreen(nWidth, nHeight);
	}
}

// The mission record from the player's weapons and ammo.
void CGameClientShell::DH_FillMissionData()
{
	m_MissionData.Clear();

	for (int i = 0; i <= m_WeaponMgr.GetLastWeaponCommandId(); i++)
	{
		if (m_PlayerStats.HaveWeapon(i))
		{
			m_MissionData.AddWeapon(i);
		}
	}

	int nLastAmmo = m_WeaponMgr.GetNumAmmoTypes();
	for (int j = 0; j <= nLastAmmo; j++)
	{
		uint32 nCount = m_PlayerStats.GetAmmoCount(j);
		if (nCount > 0)
		{
			m_MissionData.AddAmmo(j, nCount);
		}
	}
}

void CGameClientShell::ClearScreenTint()
{
	m_2f9b8.ClearAll();
	m_2f9b8.ForgetSaved();
	m_2f990.Term();
	m_2f990.Init();
	m_2afbc.m_n04 = 0;
	m_2afbc.Clear();
}

void CGameClientShell::ToggleZoom()
{
	if (!m_n324)
	{
		ZoomIn();
	}
	else
	{
		EndZoom();
	}
}

void CGameClientShell::ZoomIn()
{
	if (m_n324 == LTTRUE) return;

	m_InterfaceMgr.m_Hud.m_bFill = 0;
	m_n324 = LTTRUE;

	uint32 nWidth, nHeight;
	g_pLTClient->GetSurfaceDims(g_pLTClient->GetScreenSurface(), &nWidth, &nHeight);

	float fFovY = 0.43633232f / nWidth * nHeight;

	// Widescreen widens the horizontal field to the screen's aspect, so a wide vertical field would be corrected twice
	HCONSOLEVAR hWide = g_pLTClient->GetConsoleVar("WidescreenFOV");
	if (hWide && g_pLTClient->GetVarValueFloat(hWide) != 0.0f && nWidth * 3 > nHeight * 4)
		fFovY = 0.43633232f * 0.75f;

	g_pLTClient->GetCameraFOV(m_568.m_hCamera, &m_fFovX, &m_fFovY);
	g_pLTClient->SetCameraFOV(m_568.m_hCamera, 0.43633232f, fFovY);

	m_WeaponModel.SetVisible(LTFALSE);
}

void CGameClientShell::EndZoom()
{
	if (m_n324)
	{
		m_n324 = LTFALSE;

		if (m_568.m_hCamera)
		{
			g_pLTClient->SetCameraFOV(m_568.m_hCamera, m_fFovX, m_fFovY);
		}

		// Not under a cutscene camera, which hides the gun and shows it again when it turns off
		if (!m_568.m_bUsingExternalCamera)
		{
			m_WeaponModel.SetVisible(LTTRUE);
		}
	}
}

// NOLF's FlashScreen without the position and range. The last argument is unused.
void CGameClientShell::FlashScreen(LTVector vFlashColor, float fTime, float fRampUp, float fRampDown, LTBOOL bDieHard)
{
	m_n300			= LTTRUE;
	m_fFlashStart	= g_pLTClient->GetTime();
	m_fFlashTime	= fTime;
	m_fFlashRampUp	= fRampUp;
	m_fFlashRampDown = fRampDown;
	m_vFlashColor	= vFlashColor;
}


extern int g_bDieHardNoWeaponDrop;				// no weapon is dropped on a change while set

// The weapon for a command, filed as the primary (1-4) or secondary (0, 6, 7) weapon.
// Weapons 11-13 are never changed to this way, and 8 and 9 only to each other.
void CGameClientShell::ChangeWeapon(HMESSAGEREAD hMessage)
{
	if (!hMessage) return;
	if (m_WeaponModel.m_nWeaponId == 0xd) return;

	EndZoom();

	uint8 nCommandId = g_pLTClient->ReadFromMessageByte(hMessage);
	uint8 bAuto = g_pLTClient->ReadFromMessageByte(hMessage);

	uint8 nWeaponId = g_pWeaponMgr->GetWeaponId(nCommandId);
	if (!g_pWeaponMgr->GetWeapon(nWeaponId)) return;

	if (nWeaponId == 0xb || nWeaponId == 0xc || nWeaponId == 0xd) return;

	if (m_WeaponModel.m_nWeaponId == 8 || m_WeaponModel.m_nWeaponId == 9)
	{
		if (nWeaponId != 8 && nWeaponId != 9) return;
		DropWeapon();
	}

	CDHPlayerStats* pStats = &m_PlayerStats;
	if (nWeaponId == 0 || nWeaponId == 7 || nWeaponId == 6)
	{
		pStats->SetSecondary(nWeaponId);
	}
	else if (nWeaponId == 1 || nWeaponId == 2 || nWeaponId == 3 || nWeaponId == 4)
	{
		pStats->SetPrimary(nWeaponId);
	}

	m_WeaponModel.ChangeWeapon(nWeaponId, LTFALSE, LTFALSE);
}

// NOLF's ChangeWeapon without the zoom. Weapon 8 or 9 is dropped when the change leaves it,
// and weapon 6 with an empty clip.
void CGameClientShell::ChangeWeapon(uint8 nWeaponId, uint8 nAmmoId, uint32 dwAmmo, LTBOOL bDieHard)
{
	LTBOOL bSameWeapon = (nWeaponId == m_WeaponModel.m_nWeaponId);

	EndZoom();

	m_WeaponModel.m_bDieHard19a4 = LTFALSE;
	CDHOverlayModel* pOverlay = &m_OverlayModel;
	pOverlay->m_bDieHard40 = LTFALSE;
	pOverlay->m_bDieHard3c = LTFALSE;

	bool bEmpty = false;
	if (m_WeaponModel.m_nWeaponId == 6 && g_pGameClientShell->m_PlayerStats.GetClipCount(6) < 1)
	{
		bEmpty = true;
	}

	bool bDrop = false;
	if (m_PlayerStats.m_nCurWeapon == 8) bDrop = true;
	if (m_PlayerStats.m_nCurWeapon == 9) bDrop = true;
	if (bEmpty) bDrop = true;
	if (g_bDieHardNoWeaponDrop) bDrop = false;

	if (bDrop)
	{
		DropWeapon();
	}

	if (!m_WeaponModel.m_hObject || !bSameWeapon)
	{
		CWeaponModel* pWeaponModel = &m_WeaponModel;
		pWeaponModel->m_nDieHardLastWeaponId = (uint8)pWeaponModel->m_nWeaponId;
		pWeaponModel->Create(g_pLTClient, nWeaponId, nAmmoId, dwAmmo, bDieHard);
	}

	HMESSAGEWRITE hMessage = g_pLTClient->StartMessage(0x82);
	g_pLTClient->WriteToMessageByte(hMessage, nWeaponId);
	g_pLTClient->EndMessage(hMessage);
}

// Drops weapon 8 or 9: the server is told, then it is gone from the stats and the model
void CGameClientShell::DropWeapon()
{
	int nAmmoId = m_WeaponModel.m_nAmmoId;
	int nWeaponId = m_WeaponModel.m_nWeaponId;
	uint8 nCurWeapon = m_PlayerStats.m_nCurWeapon;
	int nClip = m_PlayerStats.GetClipCount(nCurWeapon);

	if (nWeaponId == 8 || nWeaponId == 9)
	{
		HMESSAGEWRITE hMessage = g_pLTClient->StartMessage(0x86);
		g_pLTClient->WriteToMessageByte(hMessage, nWeaponId);
		g_pLTClient->WriteToMessageByte(hMessage, nAmmoId);
		g_pLTClient->WriteToMessageDWord(hMessage, nClip);
		g_pLTClient->EndMessage2(hMessage, 2);

		m_PlayerStats.m_nCurWeapon = 0xff;
		m_PlayerStats.m_pbHaveWeapon[nWeaponId] = 0;
		m_PlayerStats.SetClipCount(nWeaponId, 0);
		m_WeaponModel.Reset();
	}
}

// The 16:9 sizes added to the Resolution list after retail's ten 4:3 modes, at 24 bits.
// A mode's number is 10 plus its index here.
const uint32 g_aDHWideModes[DH_WIDE_MODES][2] =
{
	{ 1280, 720 }, { 1366, 768 }, { 1600, 900 },
	{ 1920, 1080 }, { 2560, 1440 }, { 3840, 2160 }
};

int CGameClientShell::SetScreenMode(int nMode)
{
	DHRMode rMode;
	g_pLTClient->GetRenderMode((RMode*)&rMode);

	uint32 aModes[10][3] =
	{
		{ 640, 480, 16 }, { 640, 480, 24 },
		{ 800, 600, 16 }, { 800, 600, 24 },
		{ 1024, 768, 16 }, { 1024, 768, 24 },
		{ 1280, 1024, 16 }, { 1280, 1024, 24 },
		{ 1600, 1200, 16 }, { 1600, 1200, 24 }
	};

	if (nMode >= 10)
	{
		if (nMode >= 10 + DH_WIDE_MODES) return 1;
		rMode.m_Width = g_aDHWideModes[nMode - 10][0];
		rMode.m_Height = g_aDHWideModes[nMode - 10][1];
		rMode.m_BitDepth = 24;
	}
	else
	{
		rMode.m_Width = aModes[nMode][0];
		rMode.m_Height = aModes[nMode][1];
		rMode.m_BitDepth = aModes[nMode][2];
	}

	if (!SetRenderMode(&rMode, LTFALSE))
	{
		if (m_n2d4)
		{
			m_568.RemoveCamera();
			m_568.CreateCamera(m_334.m_hObject);
		}
		m_568.RemoveInterfaceCamera();
		m_568.CreateInterfaceCamera();
	}

	return 0;
}

#define DH_DEG2RAD(x)	((float)((x) * MATH_PI) / 180.0f)

// NOLF's, with the narrow end at 0.938 of the normal field of view
void CGameClientShell::UpdateUnderWaterFX(LTBOOL bUpdate)
{
	uint32 dwWidth = 640, dwHeight = 480;
	g_pLTClient->GetSurfaceDims(g_pLTClient->GetScreenSurface(), &dwWidth, &dwHeight);

	LTFLOAT fFovX = DH_DEG2RAD(g_vtFOVXNormal.GetFloat());
	LTFLOAT fFovY = DH_DEG2RAD(g_vtFOVYNormal.GetFloat());

	if (bUpdate)
	{
		g_pLTClient->GetCameraFOV(m_568.m_hCamera, &fFovX, &fFovY);

		LTFLOAT fSpeed = g_fDieHardFrameTime * 0.02f;

		if (m_fFovXFXDir == 0.0f)
		{
			fFovX -= fSpeed;
			fFovY += fSpeed;

			if (fFovY > DH_DEG2RAD(g_vtFOVYNormal.GetFloat()))
			{
				fFovY = DH_DEG2RAD(g_vtFOVYNormal.GetFloat());
				m_fFovXFXDir = (LTFLOAT)!m_fFovXFXDir;
			}
		}
		else
		{
			fFovX += fSpeed;
			fFovY -= fSpeed;

			if (fFovY < DH_DEG2RAD(g_vtFOVYNormal.GetFloat()) * 0.938f)
			{
				fFovY = DH_DEG2RAD(g_vtFOVYNormal.GetFloat()) * 0.938f;
				m_fFovXFXDir = (LTFLOAT)!m_fFovXFXDir;
			}
		}
	}

	if (m_568.m_hCamera)
	{
		g_pLTClient->SetCameraFOV(m_568.m_hCamera, fFovX, fFovY);
	}
}

// Fog off, at 1 to 200, in half the world's fog color. Sky fog off, at 1 to 300, and the volumetric fog off.
void CGameClientShell::ResetGlobalFog()
{
	LTVector vFog = m_2f990.m_vScale;
	LTVector vFogColor(vFog.x * 0.5f, vFog.y * 0.5f, vFog.z * 0.5f);

	char szBuf[512];

	sprintf(szBuf, "%s %f", "FogEnable", 0.0f);
	g_pLTClient->RunConsoleString(szBuf);

	sprintf(szBuf, "%s %f", "FogNearZ", 1.0f);
	g_pLTClient->RunConsoleString(szBuf);

	sprintf(szBuf, "%s %f", "FogFarZ", 200.0f);
	g_pLTClient->RunConsoleString(szBuf);

	sprintf(szBuf, "%s %f", "FogR", vFogColor.x);
	g_pLTClient->RunConsoleString(szBuf);

	sprintf(szBuf, "%s %f", "FogG", vFogColor.y);
	g_pLTClient->RunConsoleString(szBuf);

	sprintf(szBuf, "%s %f", "FogB", vFogColor.z);
	g_pLTClient->RunConsoleString(szBuf);

	sprintf(szBuf, "%s %f", "SkyFogEnable", 0.0f);
	g_pLTClient->RunConsoleString(szBuf);

	sprintf(szBuf, "%s %f", "SkyFogNearZ", 1.0f);
	g_pLTClient->RunConsoleString(szBuf);

	sprintf(szBuf, "%s %f", "SkyFogFarZ", 300.0f);
	g_pLTClient->RunConsoleString(szBuf);

	sprintf(szBuf, "%s %f", "SC_VFog", 0.0f);
	g_pLTClient->RunConsoleString(szBuf);

	sprintf(szBuf, "%s %f", "SC_VFogMinY", 0.0f);
	g_pLTClient->RunConsoleString(szBuf);

	sprintf(szBuf, "%s %f", "SC_VFogMaxY", 0.0f);
	g_pLTClient->RunConsoleString(szBuf);

	sprintf(szBuf, "%s %f", "SC_VFogDensity", 0.0f);
	g_pLTClient->RunConsoleString(szBuf);

	sprintf(szBuf, "%s %f", "SC_VFogMax", 1.0f);
	g_pLTClient->RunConsoleString(szBuf);

	sprintf(szBuf, "%s %f", "SC_VFogMaxYVal", 1.0f);
	g_pLTClient->RunConsoleString(szBuf);

	sprintf(szBuf, "%s %f", "SC_VFogMinYVal", 1.0f);
	g_pLTClient->RunConsoleString(szBuf);
}

// NOLF's FlashScreen with Die Hard's falloff. The flash needs the camera to face it within 800 units,
// fades below a cosine of 0.75 and past 400 units, and above 0.8 of full strength plays the pain and the ear ring when asked.
// fFlashRange and the two ints after fRampDown are not read.
void CGameClientShell::FlashBang(LTVector vFlashColor, LTVector vPos, LTFLOAT fFlashRange, LTFLOAT fTime,
								 LTFLOAT fRampUp, LTFLOAT fRampDown, int n30, int n34, int bForce, int bPain)
{
	LTFLOAT fMul;

	if (!bForce)
	{
		LTVector vCamPos;
		LTRotation rCamRot;
		m_568.GetCameraPosRot(&vCamPos, &rCamRot);

		LTVector vDir;
		VEC_SUB(vDir, vPos, vCamPos);
		LTFLOAT fDirMag = VEC_MAG(vDir);

		LTRotation rRot = rCamRot;
		LTVector vU, vR, vF;
		g_pLTClient->GetRotationVectors(&rRot, &vU, &vR, &vF);

		VEC_NORM(vDir);
		VEC_NORM(vF);
		LTFLOAT fDot = VEC_DOT(vDir, vF);
		if (fDot < 0.3f) return;
		if (fDirMag > 800.0f) return;

		ClientIntersectQuery iQuery;
		ClientIntersectInfo iInfo;
		iQuery.m_From = vPos;
		iQuery.m_To = vCamPos;
		if (g_pLTClient->IntersectSegment(&iQuery, &iInfo)) return;

		fMul = 1.0f;
		if (fDot < 0.75f)
		{
			fMul = (fDot - 0.3f) / (0.75f - 0.3f);
		}
		if (fDirMag > 400.0f)
		{
			fMul = (800.0f - fDirMag) * fMul / (800.0f - 400.0f);
		}

		if (fMul > 0.8f && bPain)
		{
			LTFLOAT fVolume = 100.0f;
			if (fMul < 0.85f)
			{
				fVolume = (float)((fMul - 0.8f) / (0.85f - 0.8f)) * 100.0f;
			}
			g_pClientSoundMgr->PlaySoundLocal("Sound\\Characters\\McClane\\Pain\\FlashPain.Wav", (SoundPriority)6, 0x40, (uint8)fVolume, 1.0f);
			g_pClientSoundMgr->PlaySoundLocal("Sound\\Actions\\EarRingLong.Wav", (SoundPriority)6, 0x40, 0x32, 1.0f);
		}

		fRampDown *= fMul;
		fTime *= fMul * fMul;
		fMul *= 0.97f;
	}
	else
	{
		fMul = 1.0f;
	}

	m_n2e0 = LTTRUE;
	m_f2e4 = g_pLTClient->GetTime();
	m_f2f0 = fTime;
	m_f2e8 = fRampUp;
	m_f2ec = fRampDown;
	m_v2f4.x = vFlashColor.x * fMul;
	m_v2f4.y = vFlashColor.y * fMul;
	m_v2f4.z = vFlashColor.z * fMul;
}

// NOLF's UpdateScreenFlash twice over, into light add slots 7 and 9 of the camera's light adder.
// The second flash's hold adds to the first one's color.
void CGameClientShell::UpdateScreenFlash()
{
	LTVector vColor(0.0f, 0.0f, 0.0f);
	LTFLOAT fTime = g_pLTClient->GetTime();

	if (m_n2e0)
	{
		if (m_f2e8 > 0.0f && fTime < m_f2e4 + m_f2e8)
		{
			LTFLOAT fDelta = fTime - m_f2e4;
			vColor.x = fDelta * (m_v2f4.x) / m_f2e8;
			vColor.y = fDelta * (m_v2f4.y) / m_f2e8;
			vColor.z = fDelta * (m_v2f4.z) / m_f2e8;
		}
		else if (fTime < m_f2e4 + m_f2e8 + m_f2f0)
		{
			vColor.x = m_v2f4.x;
			vColor.y = m_v2f4.y;
			vColor.z = m_v2f4.z;
		}
		else if (m_f2ec > 0.0f && fTime < m_f2e4 + m_f2e8 + (m_f2f0 + m_f2ec))
		{
			LTFLOAT fDelta = (LTFLOAT)(fTime - (m_f2e4 + m_f2e8 + m_f2f0));
			vColor.x = m_v2f4.x - (fDelta * (m_v2f4.x) / m_f2ec);
			vColor.y = m_v2f4.y - (fDelta * (m_v2f4.y) / m_f2ec);
			vColor.z = m_v2f4.z - (fDelta * (m_v2f4.z) / m_f2ec);
		}
		else
		{
			m_n2e0 = LTFALSE;
		}

		if (vColor.x < 0.0f) vColor.x = 0.0f; else if (vColor.x > 1.0f) vColor.x = 1.0f;
		if (vColor.y < 0.0f) vColor.y = 0.0f; else if (vColor.y > 1.0f) vColor.y = 1.0f;
		if (vColor.z < 0.0f) vColor.z = 0.0f; else if (vColor.z > 1.0f) vColor.z = 1.0f;

		m_2f9b8.SetSlot(7, vColor);
	}

	if (m_n300)
	{
		if (m_fFlashRampUp > 0.0f && fTime < m_fFlashStart + m_fFlashRampUp)
		{
			LTFLOAT fDelta = fTime - m_fFlashStart;
			vColor.x = fDelta * (m_vFlashColor.x) / m_fFlashRampUp;
			vColor.y = fDelta * (m_vFlashColor.y) / m_fFlashRampUp;
			vColor.z = fDelta * (m_vFlashColor.z) / m_fFlashRampUp;
		}
		else if (fTime < m_fFlashStart + m_fFlashRampUp + m_fFlashTime)
		{
			vColor.x += m_vFlashColor.x;
			vColor.y += m_vFlashColor.y;
			vColor.z += m_vFlashColor.z;
		}
		else if (m_fFlashRampDown > 0.0f && fTime < m_fFlashStart + m_fFlashRampUp + m_fFlashTime + m_fFlashRampDown)
		{
			LTFLOAT fDelta = (LTFLOAT)(fTime - (m_fFlashStart + m_fFlashRampUp + m_fFlashTime));
			vColor.x = m_vFlashColor.x - (fDelta * (m_vFlashColor.x) / m_fFlashRampDown);
			vColor.y = m_vFlashColor.y - (fDelta * (m_vFlashColor.y) / m_fFlashRampDown);
			vColor.z = m_vFlashColor.z - (fDelta * (m_vFlashColor.z) / m_fFlashRampDown);

			if (m_n320)
			{
				m_2f990.SetColor(0.0f, 0.0f, 0.0f, 0);
			}
		}
		else
		{
			m_n300 = LTFALSE;
		}

		if (vColor.x < 0.0f) vColor.x = 0.0f; else if (vColor.x > 1.0f) vColor.x = 1.0f;
		if (vColor.y < 0.0f) vColor.y = 0.0f; else if (vColor.y > 1.0f) vColor.y = 1.0f;
		if (vColor.z < 0.0f) vColor.z = 0.0f; else if (vColor.z > 1.0f) vColor.z = 1.0f;

		m_2f9b8.SetSlot(9, vColor);
	}
}

// The volume brush's special effect, as UpdateContainerFX reads it
class CVolumeBrushFX
{
public:
	uint8		GetSoundFilterId() const;	// answer unused
	LTBOOL		IsFogEnable() const;
	LTFLOAT		GetFogNearZ() const;
	LTFLOAT		GetFogFarZ() const;
	LTVector	GetFogColor() const;
	LTVector	GetTintColor() const;
	LTVector	GetLightAdd() const;
};

void DieHard_SetUnderWater(int n);

// NOLF's UpdateContainerFX without the sound filter, the water tint or the endless fall's light scale.
// Entering or leaving a liquid toggles ModelWarble and the underwater flag.
void CGameClientShell::UpdateContainerFX()
{
	LTVector vPos;
	g_pLTClient->GetObjectPos(m_568.m_hCamera, &vPos);

	HLOCALOBJ objList[1];
	uint32 dwNum = g_pLTClient->GetPointContainers(&vPos, objList, 1);

	LTVector vScale, vLightAdd;
	VEC_SET(vScale, 1.0f, 1.0f, 1.0f);
	VEC_SET(vLightAdd, 0.0f, 0.0f, 0.0f);

	char* pCurSound      = LTNULL;
	ContainerCode eCode  = CC_NO_CONTAINER;
	uint32 dwUserFlags   = USRFLG_VISIBLE;
	m_n2dc               = LTTRUE;

	if (dwNum > 0)
	{
		if (objList[0])
		{
			g_pLTClient->GetObjectUserFlags(objList[0], &dwUserFlags);
		}

		if (dwUserFlags & USRFLG_VISIBLE)
		{
			uint16 code;
			if (g_pLTClient->GetContainerCode(objList[0], &code))
			{
				eCode = (ContainerCode)code;

				LTFLOAT fTime = g_pLTClient->GetTime();

				if (m_n33d80 != eCode)
				{
					m_fContainerStartTime = fTime;

					CVolumeBrushFX* pFX = (CVolumeBrushFX*)m_sfxMgr.FindSpecialFX(0x1b, objList[0]);
					if (!pFX)
					{
						pFX = (CVolumeBrushFX*)m_sfxMgr.FindSpecialFX(0xb, objList[0]);
					}

					if (pFX)
					{
						pFX->GetSoundFilterId();

						LTBOOL bFog = pFX->IsFogEnable();
						if (bFog)
						{
							m_n2dc = LTFALSE;

							char buf[30];
							sprintf(buf, "FogEnable %d", (int)bFog);
							g_pLTClient->RunConsoleString(buf);

							sprintf(buf, "FogNearZ %d", (int)pFX->GetFogNearZ());
							g_pLTClient->RunConsoleString(buf);

							sprintf(buf, "FogFarZ %d", (int)pFX->GetFogFarZ());
							g_pLTClient->RunConsoleString(buf);

							LTVector vFogColor = pFX->GetFogColor();

							sprintf(buf, "FogR %d", (int)vFogColor.x);
							g_pLTClient->RunConsoleString(buf);

							sprintf(buf, "FogG %d", (int)vFogColor.y);
							g_pLTClient->RunConsoleString(buf);

							sprintf(buf, "FogB %d", (int)vFogColor.z);
							g_pLTClient->RunConsoleString(buf);
						}

						vScale = pFX->GetTintColor();
						vScale /= 255.0f;

						vLightAdd = pFX->GetLightAdd();
						vLightAdd /= 255.0f;
					}
				}

				switch (eCode)
				{
					case CC_WATER:
					case CC_CORROSIVE_FLUID:
					case CC_FREEZING_WATER:
					{
						pCurSound = "Sound\\Surface\\Water\\Underwater.wav";
						if (m_OverlayModel.m_bActive)
						{
							m_OverlayModel.Deactivate();
						}
						EndZoom();
					}
					break;

					case CC_ENDLESS_FALL:
					{
						LTFLOAT fFallTime = 1.0f;

						if (fTime > m_fContainerStartTime + fFallTime)
						{
							VEC_SET(vScale, 0.0f, 0.0f, 0.0f);
						}
						else
						{
							LTFLOAT fScaleStart = .3f;
							LTFLOAT fTimeLeft = (m_fContainerStartTime + fFallTime) - fTime;
							LTFLOAT fScalePercent = fTimeLeft/fFallTime;
							LTFLOAT fScale = fScaleStart * fScalePercent;

							VEC_SET(vScale, fScale, fScale, fScale);
						}
					}
					break;

					default : break;
				}
			}
		}
	}

	if (m_n33d80 != eCode)
	{
		if (m_n2dc)
		{
			ResetGlobalFog();
		}

		m_2f990.ClearLightScale(m_v33d70.x, m_v33d70.y, m_v33d70.z, 0);
		VEC_SET(m_v33d70, -1.0f, -1.0f, -1.0f);

		if (vScale.x != 1.0f || vScale.y != 1.0f || vScale.z != 1.0f)
		{
			m_2f990.SetColor(vScale.x, vScale.y, vScale.z, 0);
			VEC_COPY(m_v33d70, vScale);
		}

		if (IsLiquid((ContainerCode)m_n33d80) && !IsLiquid(eCode))
		{
			UpdateUnderWaterFX(LTFALSE);
			g_pLTClient->RunConsoleString("+ModelWarble 0");
			m_334.m_bDH50 = LTFALSE;
			DieHard_SetUnderWater(LTFALSE);
		}

		if (!IsLiquid((ContainerCode)m_n33d80) && IsLiquid(eCode))
		{
			m_334.m_bDH50 = LTTRUE;
			DieHard_SetUnderWater(LTTRUE);
			g_pLTClient->RunConsoleString("ModelWarble 1");
		}

		m_n33d80 = eCode;
		m_n33d6c = (intptr_t)objList[0];

		if (m_n33d8c)
		{
			g_pLTClient->KillSound((HLTSOUND)m_n33d8c);
			m_n33d8c = LTNULL;
		}

		if (pCurSound)
		{
			m_n33d8c = (intptr_t)g_pClientSoundMgr->PlaySoundLocal(pCurSound, (SoundPriority)5, 0x204, 0x64, 1.0f);
		}

		m_2f9b8.SetSlot(8, vLightAdd);
	}

	if (IsLiquid((ContainerCode)m_n33d80))
	{
		UpdateUnderWaterFX(LTTRUE);
	}
}

CSFXMgr::CSFXMgr()
{
	m_pClientDE = LTNULL;
}

CSFXMgr::~CSFXMgr()
{
}

