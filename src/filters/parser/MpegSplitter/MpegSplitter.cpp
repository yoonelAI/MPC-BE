/*
 * (C) 2003-2006 Gabest
 * (C) 2006-2026 see Authors.txt
 *
 * This file is part of MPC-BE.
 *
 * MPC-BE is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 3 of the License, or
 * (at your option) any later version.
 *
 * MPC-BE is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "stdafx.h"
#include <ks.h>
#include <ksmedia.h>
#include <dmodshow.h>
#include <wmcodecdsp.h>
#include <moreuuids.h>
#include "MpegSplitter.h"
#include <basestruct.h>
#include "DSUtil/FileHandle.h"

#include "filters/reader/VTSReader/VTSReader.h"
#include "apps/mplayerc/SettingsDefines.h"

// option names
#define OPT_REGKEY_MPEGSplit  L"Software\\MPC-BE Filters\\MPEG Splitter"
#define OPT_SECTION_MPEGSplit L"Filters\\MPEG Splitter"
#define OPT_ForcedSub         L"ForcedSub"
#define OPT_AudioLangOrder    L"AudioLanguageOrder"
#define OPT_SubLangOrder      L"SubtitlesLanguageOrder"
#define OPT_AC3CoreOnly       L"AC3CoreOnly"
#define OPT_SubEmptyOutput    L"SubtitleEmptyOutput"
#define OPT_SupportMVC        L"SupportMVCExtension"

#ifdef REGISTER_FILTER

const AMOVIESETUP_MEDIATYPE sudPinTypesIn[] = {
	{&MEDIATYPE_Stream, &MEDIASUBTYPE_MPEG1System},
	{&MEDIATYPE_Stream, &MEDIASUBTYPE_MPEG2_PROGRAM},
	{&MEDIATYPE_Stream, &MEDIASUBTYPE_MPEG2_TRANSPORT},
	{&MEDIATYPE_Stream, &MEDIASUBTYPE_MPEG2_PVA},
	{&MEDIATYPE_Stream, &MEDIASUBTYPE_NULL},
};

const AMOVIESETUP_PIN sudpPins[] = {
	{(LPWSTR)L"Input", FALSE, FALSE, FALSE, FALSE, &CLSID_NULL, nullptr, std::size(sudPinTypesIn), sudPinTypesIn},
	{(LPWSTR)L"Output", FALSE, TRUE, FALSE, FALSE, &CLSID_NULL, nullptr, 0, nullptr},
};

const AMOVIESETUP_FILTER sudFilter[] = {
	{&__uuidof(CMpegSplitterFilter), MpegSplitterName, MERIT_NORMAL+1, std::size(sudpPins), sudpPins, CLSID_LegacyAmFilterCategory},
	{&__uuidof(CMpegSourceFilter), MpegSourceName, MERIT_UNLIKELY, 0, nullptr, CLSID_LegacyAmFilterCategory},
};

CFactoryTemplate g_Templates[] = {
	{sudFilter[0].strName, sudFilter[0].clsID, CreateInstance<CMpegSplitterFilter>, nullptr, &sudFilter[0]},
	{sudFilter[1].strName, sudFilter[1].clsID, CreateInstance<CMpegSourceFilter>, nullptr, &sudFilter[1]},
	{L"CMpegSplitterPropertyPage", &__uuidof(CMpegSplitterSettingsWnd), CreateInstance<CInternalPropertyPageTempl<CMpegSplitterSettingsWnd> >},
};

int g_cTemplates = std::size(g_Templates);

STDAPI DllRegisterServer()
{
	DeleteRegKey(L"Media Type\\Extensions\\", L".ts");

	RegisterSourceFilter(CLSID_AsyncReader, MEDIASUBTYPE_MPEG1System, L"0,16,FFFFFFFFF100010001800001FFFFFFFF,000001BA2100010001800001000001BB", nullptr);
	RegisterSourceFilter(CLSID_AsyncReader, MEDIASUBTYPE_MPEG2_PROGRAM, L"0,5,FFFFFFFFC0,000001BA40", nullptr);
	RegisterSourceFilter(CLSID_AsyncReader, MEDIASUBTYPE_MPEG2_PVA, L"0,8,fffffc00ffe00000,4156000055000000", nullptr);

	const std::vector<LPCWSTR> chkbytes = {
		L"0,1,,47,188,1,,47,376,1,,47",
		L"4,1,,47,196,1,,47,388,1,,47",
		L"0,4,,54467263,1660,1,,47",    // TFrc
		L"0,8,,4D504C5330323030",       // MPLS0200
		L"0,8,,4D504C5330313030",       // MPLS0100
		L"0,4,,494D4B48",               // IMKH
	};

	RegisterSourceFilter(CLSID_AsyncReader, MEDIASUBTYPE_MPEG2_TRANSPORT, chkbytes, nullptr);

	return AMovieDllRegisterServer2(TRUE);
}

STDAPI DllUnregisterServer()
{
	return AMovieDllRegisterServer2(FALSE);
}

#include "filters/filters/Filters.h"

CFilterApp theApp;

#else

#include "DSUtil/Profile.h"

#endif

static CString GetMediaTypeDesc(const CMediaType *pMediaType, const CHdmvClipInfo::Stream *pClipInfo, const PES_STREAM_TYPE pesStreamType, LPCSTR ISO_639_codes)
{
	const WCHAR *pPresentationDesc = nullptr;

	if (pClipInfo) {
		pPresentationDesc = StreamTypeToName(pClipInfo->m_Type);
	} else {
		pPresentationDesc = StreamTypeToName(pesStreamType);
	}

	CString MajorType;
	std::list<CString> Infos;

	const auto ISO_639_codes_to_language = [](LPCSTR ISO_639_codes) {
		if (ISO_639_codes[0]) {
			if (strchr(ISO_639_codes, ',')) {
				std::list<CStringA> codes;
				Explode(CStringA(ISO_639_codes), codes, ',');

				CString languages;
				bool bFirst = true;

				for (const auto& code : codes) {
					if (code.GetLength() == 3) {
						if (bFirst) {
							languages = ISO6392ToLanguage(code);
							bFirst = false;
						} else {
							languages += L", " + ISO6392ToLanguage(code);
						}
					}
				}
				return languages;
			} else {
				return ISO6392ToLanguage(ISO_639_codes);
			}
		}

		return CString(L"");
	};


	if (pMediaType->majortype == MEDIATYPE_Video) {
		MajorType = L"Video";
		if (pMediaType->subtype == MEDIASUBTYPE_DVD_SUBPICTURE
			|| pMediaType->subtype == MEDIASUBTYPE_SVCD_SUBPICTURE
			|| pMediaType->subtype == MEDIASUBTYPE_CVD_SUBPICTURE) {
			MajorType = L"Subtitle";
		}

		const CString language = ISO_639_codes_to_language(pClipInfo ? pClipInfo->m_LanguageCode : ISO_639_codes);
		if (!language.IsEmpty()) {
			Infos.emplace_back(language);
		}

		const VIDEOINFOHEADER *pVideoInfo = nullptr;
		const VIDEOINFOHEADER2 *pVideoInfo2 = nullptr;

		if (pMediaType->formattype == FORMAT_VideoInfo) {
			pVideoInfo = GetFormatHelper<VIDEOINFOHEADER>(pMediaType);

			if (pVideoInfo->bmiHeader.biCompression == FCC('drac')) {
				Infos.emplace_back(L"DIRAC");
			}

		} else if (pMediaType->formattype == FORMAT_MPEGVideo) {
			Infos.emplace_back(L"MPEG");

			const MPEG1VIDEOINFO *pInfo = GetFormatHelper<MPEG1VIDEOINFO>(pMediaType);

			pVideoInfo = &pInfo->hdr;

		} else if (pMediaType->formattype == FORMAT_MPEG2_VIDEO) {
			const MPEG2VIDEOINFO *pInfo = GetFormatHelper<MPEG2VIDEOINFO>(pMediaType);

			pVideoInfo2 = &pInfo->hdr;

			bool bIsAVC		= false;
			bool bIsHEVC	= false;
			bool bIsVVC		= false;
			bool bIsMPEG2	= false;

			if (pInfo->hdr.bmiHeader.biCompression == FCC('AVC1') || pInfo->hdr.bmiHeader.biCompression == FCC('H264')) {
				bIsAVC = true;
				Infos.emplace_back(L"H.264/AVC");
			} else if (pInfo->hdr.bmiHeader.biCompression == FCC('AMVC')) {
				bIsAVC = true;
				Infos.emplace_back(L"MVC (Full)");
			} else if (pInfo->hdr.bmiHeader.biCompression == FCC('EMVC')) {
				bIsAVC = true;
				Infos.emplace_back(L"MVC (Subset)");
			} else if (pInfo->hdr.bmiHeader.biCompression == 0) {
				Infos.emplace_back(L"MPEG2");
				bIsMPEG2 = true;
			} else if (pInfo->hdr.bmiHeader.biCompression == FCC('HEVC') || pInfo->hdr.bmiHeader.biCompression == FCC('HVC1')) {
				Infos.emplace_back(L"H.265/HEVC");
				bIsHEVC = true;
			} else if (pInfo->hdr.bmiHeader.biCompression == FCC('VVC1')) {
				Infos.emplace_back(L"H.266/VVC");
				bIsVVC = true;
			} else {
				WCHAR Temp[5];
				memset(Temp, 0, sizeof(Temp));
				Temp[0] = (pInfo->hdr.bmiHeader.biCompression >> 0) & 0xFF;
				Temp[1] = (pInfo->hdr.bmiHeader.biCompression >> 8) & 0xFF;
				Temp[2] = (pInfo->hdr.bmiHeader.biCompression >> 16) & 0xFF;
				Temp[3] = (pInfo->hdr.bmiHeader.biCompression >> 24) & 0xFF;
				Infos.emplace_back(Temp);
			}

			if (bIsMPEG2) {
				Infos.emplace_back(MPEG2_Profile[pInfo->dwProfile]);
			} else if (pInfo->dwProfile) {
				if (bIsAVC) {
					switch (pInfo->dwProfile) {
						case 44:
							Infos.emplace_back(L"CAVLC Profile");
							break;
						case 66:
							Infos.emplace_back(L"Baseline Profile");
							break;
						case 77:
							Infos.emplace_back(L"Main Profile");
							break;
						case 88:
							Infos.emplace_back(L"Extended Profile");
							break;
						case 100:
							Infos.emplace_back(L"High Profile");
							break;
						case 110:
							Infos.emplace_back(L"High 10 Profile");
							break;
						case 118:
							Infos.emplace_back(L"Multiview High Profile");
							break;
						case 122:
							Infos.emplace_back(L"High 4:2:2 Profile");
							break;
						case 244:
							Infos.emplace_back(L"High 4:4:4 Profile");
							break;
						case 128:
							Infos.emplace_back(L"Stereo High Profile");
							break;
						default:
							Infos.emplace_back(FormatString(L"Profile %u", pInfo->dwProfile));
							break;
					}
				} else if (bIsHEVC) {
					switch (pInfo->dwProfile) {
						case 1:
							Infos.emplace_back(L"Main Profile");
							break;
						case 2:
							Infos.emplace_back(L"Main/10 Profile");
							break;
						default:
							Infos.emplace_back(FormatString(L"Profile %u", pInfo->dwProfile));
							break;
					}
				} else if (bIsVVC) {
					switch (pInfo->dwProfile) {
						case 1:
							Infos.emplace_back(L"Main/10 Profile");
							break;
						case 33:
							Infos.emplace_back(L"Main/10 4:4:4 Profile");
							break;
						default:
							Infos.emplace_back(FormatString(L"Profile %u", pInfo->dwProfile));
							break;
					}
				} else {
					Infos.emplace_back(FormatString(L"Profile %u", pInfo->dwProfile));
				}
			}

			if (bIsMPEG2) {
				Infos.emplace_back(MPEG2_Level[pInfo->dwLevel]);
			} else if (pInfo->dwLevel) {
				if (bIsAVC) {
					Infos.emplace_back(FormatString(L"Level %1.1f", double(pInfo->dwLevel) / 10.0));
				} else if (bIsHEVC) {
					Infos.emplace_back(FormatString(L"Level %u.%u", pInfo->dwLevel / 30, (pInfo->dwLevel % 30) / 3));
				} else {
					Infos.emplace_back(FormatString(L"Level %u", pInfo->dwLevel));
				}
			}
		} else if (pMediaType->formattype == FORMAT_VIDEOINFO2) {
			pVideoInfo2 = GetFormatHelper<VIDEOINFOHEADER2>(pMediaType);

			DWORD CodecType = pVideoInfo2->bmiHeader.biCompression;
			if (CodecType == FCC('WVC1')) {
				Infos.emplace_back(L"VC-1");
			} else if (CodecType == FCC('AV01')) {
				Infos.emplace_back(L"AV1");
			} else if (CodecType) {
				WCHAR Temp[5];
				memset(Temp, 0, sizeof(Temp));
				Temp[0] = (CodecType >> 0) & 0xFF;
				Temp[1] = (CodecType >> 8) & 0xFF;
				Temp[2] = (CodecType >> 16) & 0xFF;
				Temp[3] = (CodecType >> 24) & 0xFF;
				Infos.emplace_back(Temp);
			}
		} else if (pMediaType->subtype == MEDIASUBTYPE_DVD_SUBPICTURE) {
			Infos.emplace_back(L"DVD Sub Picture");
		} else if (pMediaType->subtype == MEDIASUBTYPE_SVCD_SUBPICTURE) {
			Infos.emplace_back(L"SVCD Sub Picture");
		} else if (pMediaType->subtype == MEDIASUBTYPE_CVD_SUBPICTURE) {
			Infos.emplace_back(L"CVD Sub Picture");
		}

		if (pVideoInfo2) {
			if (pVideoInfo2->bmiHeader.biWidth && pVideoInfo2->bmiHeader.biHeight) {
				Infos.emplace_back(FormatString(L"%dx%d", pVideoInfo2->bmiHeader.biWidth, pVideoInfo2->bmiHeader.biHeight));
			}
			if (pVideoInfo2->AvgTimePerFrame) {
				Infos.emplace_back(FormatString(L"%.3f fps", 10000000.0 / pVideoInfo2->AvgTimePerFrame));
			}
			if (pVideoInfo2->dwBitRate) {
				Infos.emplace_back(FormatBitrate(pVideoInfo2->dwBitRate));
			}
		} else if (pVideoInfo) {
			if (pVideoInfo->bmiHeader.biWidth && pVideoInfo->bmiHeader.biHeight) {
				Infos.emplace_back(FormatString(L"%dx%d", pVideoInfo->bmiHeader.biWidth, pVideoInfo->bmiHeader.biHeight));
			}
			if (pVideoInfo->AvgTimePerFrame) {
				Infos.emplace_back(FormatString(L"%.3f fps", 10000000.0 / pVideoInfo->AvgTimePerFrame));
			}
			if (pVideoInfo->dwBitRate) {
				Infos.emplace_back(FormatBitrate(pVideoInfo->dwBitRate));
			}
		}

	} else if (pMediaType->majortype == MEDIATYPE_Audio) {
		MajorType = L"Audio";

		const CString language = ISO_639_codes_to_language(pClipInfo ? pClipInfo->m_LanguageCode : ISO_639_codes);
		if (!language.IsEmpty()) {
			Infos.emplace_back(language);
		}

		if (pMediaType->formattype == FORMAT_WaveFormatEx) {
			const WAVEFORMATEX *pInfo = GetFormatHelper<WAVEFORMATEX>(pMediaType);

			if (pMediaType->subtype == MEDIASUBTYPE_DVD_LPCM_AUDIO) {
				Infos.emplace_back(L"DVD LPCM");
			} else if (pMediaType->subtype == MEDIASUBTYPE_HDMV_LPCM_AUDIO) {
				const WAVEFORMATEX_HDMV_LPCM *pInfoHDMV = GetFormatHelper<WAVEFORMATEX_HDMV_LPCM>(pMediaType);
				UNREFERENCED_PARAMETER(pInfoHDMV);
				Infos.emplace_back(L"HDMV LPCM");
			}
			if (pMediaType->subtype == MEDIASUBTYPE_DOLBY_DDPLUS) {
				CString codecName(L"Dolby Digital Plus");
				if (pInfo->cbSize == 1) {
					const auto flag = (reinterpret_cast<const BYTE*>(pInfo + 1))[0];
					if (flag == 1) {
						codecName.Append(L" + Atmos");
					}
				}

				Infos.emplace_back(codecName);
			} else if (pMediaType->subtype == MEDIASUBTYPE_DOLBY_TRUEHD) {
				CString codecName(L"Dolby TrueHD");
				if (pInfo->cbSize == 1) {
					const auto flag = (reinterpret_cast<const BYTE*>(pInfo + 1))[0];
					if (flag == 1) {
						codecName.Append(L" + Atmos");
					}
				}

				Infos.emplace_back(codecName);
			} else if (pMediaType->subtype == MEDIASUBTYPE_MLP) {
				Infos.emplace_back(L"MLP");
			} else if (pMediaType->subtype == MEDIASUBTYPE_AES3) {
				Infos.emplace_back(L"SMPTE 302M");
			} else if (pMediaType->subtype == MEDIASUBTYPE_DOLBY_AC4) {
				Infos.emplace_back(L"Dolby AC-4");
			} else {
				switch (pInfo->wFormatTag) {
					case WAVE_FORMAT_PS2_PCM: {
						Infos.emplace_back(L"PS2 PCM");
					}
					break;
					case WAVE_FORMAT_PS2_ADPCM: {
						Infos.emplace_back(L"PS2 ADPCM");
					}
					break;
					case WAVE_FORMAT_ADX_ADPCM: {
						Infos.emplace_back(L"ADX ADPCM");
					}
					break;
					case WAVE_FORMAT_DTS2:
						if (pInfo->cbSize == 1) {
							LPCWSTR desc = GetDTSHDDescription((reinterpret_cast<const BYTE*>(pInfo + 1))[0]);
							if (desc) {
								Infos.emplace_back(desc);
								break;
							}
						}
						if (pPresentationDesc) {
							Infos.emplace_back(pPresentationDesc);
						} else {
							Infos.emplace_back(L"DTS");
						}
						break;
					case WAVE_FORMAT_DOLBY_AC3: {
						Infos.emplace_back(L"Dolby Digital");
					}
					break;
					case WAVE_FORMAT_RAW_AAC1: {
						Infos.emplace_back(L"AAC");
					}
					break;
					case WAVE_FORMAT_LATM_AAC: {
						Infos.emplace_back(L"AAC (LATM)");
					}
					break;
					case WAVE_FORMAT_MPEGLAYER3: {
						Infos.emplace_back(L"MP3");
					}
					break;
					case WAVE_FORMAT_MPEG: {
						const MPEG1WAVEFORMAT* pInfoMPEG1 = GetFormatHelper<MPEG1WAVEFORMAT>(pMediaType);

						int layer = GetHighestBitSet32(pInfoMPEG1->fwHeadLayer) + 1;
						Infos.emplace_back(FormatString(L"MPEG1 - Layer %d", layer));
					}
					break;
					case WAVE_FORMAT_ALAW:
						Infos.emplace_back(L"A-law PCM");
						break;
					case WAVE_FORMAT_MULAW:
						Infos.emplace_back(L"mu-law PCM");
						break;
					case WAVE_FORMAT_OPUS:
						Infos.emplace_back(L"Opus");
						break;
				}
			}

			if (pClipInfo && (pClipInfo->m_SampleRate == BDVM_SampleRate_48_192 || pClipInfo->m_SampleRate == BDVM_SampleRate_48_96)) {
				switch (pClipInfo->m_SampleRate) {
					case BDVM_SampleRate_48_192:
						Infos.emplace_back(FormatString(L"192(48) kHz"));
						break;
					case BDVM_SampleRate_48_96:
						Infos.emplace_back(FormatString(L"96(48) kHz"));
						break;
				}
			} else if (pInfo->nSamplesPerSec) {
				Infos.emplace_back(FormatString(L"%.1f kHz", double(pInfo->nSamplesPerSec) / 1000.0));
			}
			if (pInfo->nChannels) {
				DWORD layout = 0;
				if (IsWaveFormatExtensible(pInfo)) {
					const WAVEFORMATEXTENSIBLE* wfex = (WAVEFORMATEXTENSIBLE*)pInfo;
					layout = wfex->dwChannelMask;
				} else {
					layout = GetDefChannelMask(pInfo->nChannels);
				}

				BYTE lfe = 0;
				WORD nChannels = pInfo->nChannels;
				if (layout & SPEAKER_LOW_FREQUENCY) {
					nChannels--;
					lfe = 1;
				}
				Infos.emplace_back(FormatString(L"%u.%u chn", nChannels, lfe));
			}
			if (pInfo->wBitsPerSample) {
				Infos.emplace_back(FormatString(L"%u bit", pInfo->wBitsPerSample));
			}
			if (pInfo->nAvgBytesPerSec) {
				if (pesStreamType != AUDIO_STREAM_DTS_HD_MASTER_AUDIO) {
					Infos.emplace_back(FormatBitrate(pInfo->nAvgBytesPerSec * 8));
				}
			}

		}
	} else if (pMediaType->majortype == MEDIATYPE_Subtitle) {
		MajorType = L"Subtitle";

		if (pPresentationDesc == nullptr) {
			if (pMediaType->subtype == MEDIASUBTYPE_DVB_SUBTITLES) {
				pPresentationDesc = L"DVB";
			} else if (pMediaType->subtype == MEDIASUBTYPE_UTF8) {
				pPresentationDesc = L"Teletext";
			}
		}

		if (pPresentationDesc) {
			Infos.emplace_back(pPresentationDesc);
		}

		const CString language = ISO_639_codes_to_language(pClipInfo ? pClipInfo->m_LanguageCode : ISO_639_codes);
		if (!language.IsEmpty()) {
			Infos.emplace_front(language);
		} else if (pMediaType->cbFormat == sizeof(SUBTITLEINFO)) {
			const SUBTITLEINFO *pInfo = GetFormatHelper<SUBTITLEINFO>(pMediaType);
			const CString language = ISO_639_codes_to_language(pInfo->IsoLang);
			if (!language.IsEmpty()) {
				Infos.emplace_front(language);
			}
			if (pInfo->TrackName[0]) {
				Infos.emplace_back(pInfo->TrackName);
			}
		}
	}

	if (!Infos.empty()) {
		CString Ret;

		Ret += MajorType;
		Ret += L" - ";

		bool bFirst = true;

		for (const auto& String : Infos) {
			if (bFirst) {
				Ret += String;
				bFirst = false;
			} else {
				Ret += L", " + String;
			}
		}

		return Ret;
	}
	return L"";
}

//
// CMpegSplitterFilter
//

CMpegSplitterFilter::CMpegSplitterFilter(LPUNKNOWN pUnk, HRESULT* phr, const CLSID& clsid)
	: CBaseSplitterFilter(L"CMpegSplitterFilter", pUnk, phr, clsid)
	, m_pPipoBimbo(false)
	, m_rtPlaylistDuration(0)
	, m_rtStartOffset(0)
	, m_rtSeekOffset(INVALID_TIME)
	, m_rtMin(0)
	, m_rtMax(0)
	, m_rtGlobalPCRTimeStamp(INVALID_TIME)
	, m_length(0)
	, m_ForcedSub(false)
	, m_AC3CoreOnly(0)
	, m_SubEmptyPin(false)
	, m_bSupportMVCExtension(true)
	, m_hasHdmvDvbSubPin(false)
	, m_bIsBD(false)
{
	m_nFlag |= SOURCE_SUPPORT_URL;
	m_nFlag |= PACKET_PTS_DISCONTINUITY;

#ifdef REGISTER_FILTER
	CRegKey key;
	if (ERROR_SUCCESS == key.Open(HKEY_CURRENT_USER, OPT_REGKEY_MPEGSplit, KEY_READ)) {
		WCHAR buff[256] = { 0 };
		ULONG len = std::size(buff);
		if (ERROR_SUCCESS == key.QueryStringValue(OPT_AudioLangOrder, buff, &len)) {
			m_AudioLanguageOrder = CString(buff);
		}

		len = std::size(buff);
		memset(buff, 0, sizeof(buff));
		if (ERROR_SUCCESS == key.QueryStringValue(OPT_SubLangOrder, buff, &len)) {
			m_SubtitlesLanguageOrder = CString(buff);
		}

		DWORD dw;
		if (ERROR_SUCCESS == key.QueryDWORDValue(OPT_ForcedSub, dw)) {
			m_ForcedSub = !!dw;
		}

		if (ERROR_SUCCESS == key.QueryDWORDValue(OPT_AC3CoreOnly, dw)) {
			m_AC3CoreOnly = dw;
		}

		if (ERROR_SUCCESS == key.QueryDWORDValue(OPT_SubEmptyOutput, dw)) {
			m_SubEmptyPin = !!dw;
		}

		if (ERROR_SUCCESS == key.QueryDWORDValue(OPT_SupportMVC, dw)) {
			m_bSupportMVCExtension = !!dw;
		}
	}
#else
	CProfile& profile = AfxGetProfile();
	profile.ReadBool(OPT_SECTION_MPEGSplit, OPT_ForcedSub, m_ForcedSub);
	profile.ReadInt(OPT_SECTION_MPEGSplit, OPT_AC3CoreOnly, m_AC3CoreOnly);
	profile.ReadBool(OPT_SECTION_MPEGSplit, OPT_SubEmptyOutput, m_SubEmptyPin);
	profile.ReadBool(OPT_SECTION_MPEGSplit, OPT_SupportMVC, m_bSupportMVCExtension);
#endif
}

void CMpegSplitterFilter::GetMediaTypes(CMpegSplitterFile::stream_type sType, std::vector<CMediaType>& mts)
{
	if (sType >= CMpegSplitterFile::stream_type::video && sType <= CMpegSplitterFile::stream_type::subpic) {
		for (const auto& s : m_pFile->m_streams[sType]) {
			mts.insert(mts.end(), s.mts.begin(), s.mts.end());
		}
	}
}

bool CMpegSplitterFilter::IsHdmvDvbSubPinDrying()
{
	if (m_hasHdmvDvbSubPin) {
		for (const auto pPin : m_pActivePins) {
			if (((CMpegSplitterOutputPin*)pPin)->NeedNextSubtitle()) {
				return true;
			}
		}
	}

	return false;
}

STDMETHODIMP CMpegSplitterFilter::NonDelegatingQueryInterface(REFIID riid, void** ppv)
{
	CheckPointer(ppv, E_POINTER);

	return
		QI(IMpegSplitterFilter)
		QI(ISpecifyPropertyPages)
		QI(ISpecifyPropertyPages2)
		QI(IAMStreamSelect)
		QI(IExFilterInfo)
		__super::NonDelegatingQueryInterface(riid, ppv);
}

STDMETHODIMP CMpegSplitterFilter::GetClassID(CLSID* pClsID)
{
	CheckPointer (pClsID, E_POINTER);

	if (m_pPipoBimbo) {
		memcpy(pClsID, &CLSID_WMAsfReader, sizeof(GUID));
		return S_OK;
	} else {
		return __super::GetClassID(pClsID);
	}
}

STDMETHODIMP CMpegSplitterFilter::QueryFilterInfo(FILTER_INFO* pInfo)
{
	CheckPointer(pInfo, E_POINTER);
	ValidateReadWritePtr(pInfo, sizeof(FILTER_INFO));

	if (m_pName && m_pName[0]==L'M' && m_pName[1]==L'P' && m_pName[2]==L'C') {
		(void)StringCchCopyW(pInfo->achName, NUMELMS(pInfo->achName), m_pName);
	} else {
		wcscpy_s(pInfo->achName, MpegSourceName);
	}
	pInfo->pGraph = m_pGraph;
	if (m_pGraph) {
		m_pGraph->AddRef();
	}

	return S_OK;
}

void CMpegSplitterFilter::ReadClipInfo(LPCOLESTR pszFileName)
{
	if (wcslen(pszFileName) > 0) {
		WCHAR Drive[_MAX_DRIVE] = { 0 };
		WCHAR Dir[_MAX_DIR] = { 0 };
		WCHAR Filename[_MAX_FNAME] = { 0 };
		WCHAR Ext[_MAX_EXT] = { 0 };

		if (_wsplitpath_s(pszFileName, Drive, std::size(Drive), Dir, std::size(Dir), Filename, std::size(Filename), Ext, std::size(Ext)) == 0) {
			CString strClipInfo;

			_wcslwr_s(Ext, std::size(Ext));

			if (wcscmp(Ext, L".ssif") == 0) {
				if (Drive[0]) {
					strClipInfo.Format(L"%s\\%s\\..\\..\\CLIPINF\\%s.clpi", Drive, Dir, Filename);
				} else {
					strClipInfo.Format(L"%s\\..\\..\\CLIPINF\\%s.clpi", Dir, Filename);
				}
			} else {
				if (Drive[0]) {
					strClipInfo.Format(L"%s\\%s\\..\\CLIPINF\\%s.clpi", Drive, Dir, Filename);
				} else {
					strClipInfo.Format(L"%s\\..\\CLIPINF\\%s.clpi", Dir, Filename);
				}
			}

			m_ClipInfo.ReadInfo(strClipInfo);
		}
	}
}

STDMETHODIMP CMpegSplitterFilter::Load(LPCOLESTR pszFileName, const AM_MEDIA_TYPE* pmt)
{
	const CStringW ext = GetFileExt(pszFileName).MakeLower();

	if (ext == L".iso" || ext == L".mdf") { // ignore the disk images without signature
		return E_ABORT;
	}

	return __super::Load(pszFileName, pmt);
}

HRESULT CMpegSplitterFilter::DeliverPacket(std::unique_ptr<CPacket> p)
{
	// BDMenu D-12: a deferred live audio switch decides about the old and the new track's packets
	if (m_pBDNavSource && m_dwBDNavSwitchTo != DWORD_MAX) {
		if (BDNavAudioSwitchPacket(p)) {
			return S_OK;
		}
	}

	const DWORD TrackNumber = p->TrackNumber;

	// BDMenu D-9 (2026-12-08, measurement): remember the last three audio packets that go downstream,
	// so a clip change can say whether the old clip's final frame was complete. The audio-ness of a
	// track is resolved once and cached.
	if (m_pBDNavSource && p->rtStart != INVALID_TIME) {
		auto itPid = m_d9AudioPid.find(TrackNumber);
		if (itPid == m_d9AudioPid.end()) {
			CBaseSplitterOutputPin* pPin = GetOutputPin(TrackNumber);
			const bool bAudio = pPin && pPin->CurrentMediaType().majortype == MEDIATYPE_Audio;
			itPid = m_d9AudioPid.emplace(TrackNumber, bAudio).first;
		}
		if (itPid->second) {
			m_d9Ring[0] = m_d9Ring[1];
			m_d9Ring[1] = m_d9Ring[2];
			m_d9Ring[2].rtStart = p->rtStart;
			m_d9Ring[2].rtStop = p->rtStop;
			m_d9Ring[2].size = (UINT)p->size();
			m_d9Ring[2].sync = p->bSyncPoint;
			if (m_d9RingCount < 3) {
				m_d9RingCount++;
			}
		}
	}

	if (m_bUseMVCExtension) {
		if (TrackNumber == m_dwMVCExtensionTrackNumber) {
			m_MVCExtensionQueue.emplace_back(std::move(p));
		} else if (TrackNumber == m_dwMasterH264TrackNumber) {
			m_MVCBaseQueue.emplace_back(std::move(p));
			if (m_MVCExtensionQueue.empty()) {
				return S_OK;
			}

			for (auto& pMVCBasePacket : m_MVCBaseQueue) {
				for (const auto& pMVCExtensionPacket : m_MVCExtensionQueue) {
					if (pMVCExtensionPacket->rtStart == pMVCBasePacket->rtStart) {
						pMVCBasePacket->AppendData(*pMVCExtensionPacket);
						m_MVCExtensionQueue.erase(m_MVCExtensionQueue.begin());

						__super::DeliverPacket(std::move(pMVCBasePacket));
						m_MVCBaseQueue.erase(m_MVCBaseQueue.begin());
						break;
					} else if (pMVCExtensionPacket->rtStart < pMVCBasePacket->rtStart) {
						DLog(L"CMpegSplitterFilter::DeliverPacket() : Dropping MVC extension %I64d, base is %I64d", pMVCExtensionPacket->rtStart, pMVCBasePacket->rtStart);
						m_MVCExtensionQueue.erase(m_MVCExtensionQueue.begin());
					} else {
						DLog(L"CMpegSplitterFilter::DeliverPacket() : Dropping base %I64d, next MVC extension is %I64d", pMVCBasePacket->rtStart, pMVCExtensionPacket->rtStart);
						m_MVCBaseQueue.erase(m_MVCBaseQueue.begin());
						break;
					}
				}
			}
		} else {
			return __super::DeliverPacket(std::move(p));
		}

		return S_OK;
	} else if (m_bHandleDVStream) {
		if (TrackNumber == m_dwMasterDVTrackNumber) {
			if (m_MasterDVStreamPacket) {
				__super::DeliverPacket(std::move(m_MasterDVStreamPacket));
			}
			m_MasterDVStreamPacket = std::move(p);
		} else if (TrackNumber == m_dwSecondaryDVTrackNumber) {
			if (m_MasterDVStreamPacket && p->rtStart == m_MasterDVStreamPacket->rtStart) {
				CH265Nalu Nalu;
				Nalu.SetBuffer(p->data(), p->size());
				while (Nalu.ReadNext()) {
					auto nalu_type = Nalu.GetType();
					if (nalu_type == NALU_TYPE_HEVC_UNSPEC62) {
						// Dolby Vision RPU
						// TODO - check for NALU_TYPE_HEVC_EOSEQ
						m_MasterDVStreamPacket->AppendData(Nalu.GetNALBuffer(), Nalu.GetLength());
						return __super::DeliverPacket(std::move(m_MasterDVStreamPacket));
					}
				}
			}
		} else {
			return __super::DeliverPacket(std::move(p));
		}

		return S_OK;
	}

	return __super::DeliverPacket(std::move(p));
}

template<typename T>
inline HRESULT CMpegSplitterFilter::HandleMPEGPacket(const DWORD TrackNumber, const __int64 nBytes, const T& h, const REFERENCE_TIME rtStartOffset, const BOOL bStreamUsePTS, const UINT32 Flag/* = 0*/)
{
	HRESULT hr = S_OK;

	if (nBytes > 0) {
		if (bStreamUsePTS) {
			const BOOL bPacketStart = h.fpts;

			std::unique_ptr<CPacket>& p = pPackets[TrackNumber];
			if (bPacketStart && p) {
				if (p->bSyncPoint) {
					if (m_rtSeekOffset != INVALID_TIME && p->rtStart < m_rtSeekOffset) {
						DLog(L"CMpegSplitterFilter::HandleMPEGPacket() : [%u] Dropping packet %I64d, seek offset is %I64d", p->TrackNumber, p->rtStart, m_rtSeekOffset);
					} else {
						hr = DeliverPacket(std::move(p));
					}
				}
				p.reset();
			}

			if (!p) {
				if (!bPacketStart) {
					DLog(L"CMpegSplitterFilter::HandleMPEGPacket() : [%u] Dropping incomplete packet, size %I64d", TrackNumber, nBytes);
					return S_OK;
				}

				p.reset(DNew CPacket());
				p->TrackNumber = TrackNumber;
				p->nBDNavEpoch = m_nBDNavEpochSeq;
				p->bSyncPoint  = bPacketStart;
				p->rtStart     = h.fpts ? (h.pts - rtStartOffset) : INVALID_TIME;
				p->rtStop      = (p->rtStart == INVALID_TIME) ? INVALID_TIME : p->rtStart + 1;
				p->Flag        = Flag;
			}

			size_t oldSize = p->size();
			size_t newSize = p->size() + nBytes;
			p->resize(newSize);
			hr = m_pFile->ByteRead(p->data() + oldSize, nBytes);
		} else {
			REFERENCE_TIME rtStart = INVALID_TIME;
			if (h.fpts) {
				rtStart = h.pts - rtStartOffset;
			} else if (m_rtGlobalPCRTimeStamp != INVALID_TIME) {
				rtStart = m_rtGlobalPCRTimeStamp - rtStartOffset;
			}

			std::unique_ptr<CPacket> p(DNew CPacket());
			p->TrackNumber = TrackNumber;
			p->nBDNavEpoch = m_nBDNavEpochSeq;
			p->rtStart     = rtStart;
			p->rtStop      = (p->rtStart == INVALID_TIME) ? INVALID_TIME : p->rtStart + 1;
			p->bSyncPoint  = p->rtStart != INVALID_TIME;
			p->Flag        = Flag;
			p->resize(nBytes);
			m_pFile->ByteRead(p->data(), nBytes);
			hr = DeliverPacket(std::move(p));
		}
	}

	return hr;
}

HRESULT CMpegSplitterFilter::DemuxNextPacket(const REFERENCE_TIME rtStartOffset)
{
	if (!m_pFile->IsStreaming() && !m_pFile->GetRemaining()) {
		return E_FAIL;
	}

	HRESULT hr = S_OK;
	BYTE b;

	if (m_pFile->m_type == MPEG_TYPES::mpeg_ps) {
		if (!m_pFile->NextMpegStartCode(b)) {
			return S_FALSE;
		}

		if (b == 0xba) { // program stream header
			CMpegSplitterFile::pshdr h;
			if (!m_pFile->ReadPS(h)) {
				return S_FALSE;
			}
		} else if (b == 0xbb) { // program stream system header
			CMpegSplitterFile::pssyshdr h;
			if (!m_pFile->ReadPSS(h)) {
				return S_FALSE;
			}
		} else if ((b >= 0xbd && b < 0xf0) || (b == 0xfd)) { // pes packet
			CMpegSplitterFile::peshdr peshdr;
			if (!m_pFile->ReadPES(peshdr, b) || !peshdr.len) {
				return S_FALSE;
			}

			const __int64 pos = m_pFile->GetPos();

			const DWORD TrackNumber = m_pFile->AddStream(0, b, peshdr.id_ext, peshdr.len);
			if (GetOutputPin(TrackNumber)) {
				const __int64 nBytes = peshdr.len - (m_pFile->GetPos() - pos);
				hr = HandleMPEGPacket(TrackNumber, nBytes, peshdr, rtStartOffset, m_pFile->m_streamData[TrackNumber].usePTS);
			}
			m_pFile->Seek(pos + peshdr.len);
		}
	} else if (m_pFile->m_type == MPEG_TYPES::mpeg_ts) {
		CMpegSplitterFile::trhdr h;
		if (!m_pFile->ReadTR(h)) {
			return S_FALSE;
		}

		if (h.fPCR) {
			m_rtGlobalPCRTimeStamp = h.PCR;
		}

		if (h.payload && ISVALIDPID(h.pid)) {
			const DWORD TrackNumber = h.pid;
			// BDMenu D-12: the target of a pending audio switch is parsed before it owns the pin
			if (GetOutputPin(TrackNumber) || TrackNumber == m_dwMVCExtensionTrackNumber || TrackNumber == m_dwSecondaryDVTrackNumber
					|| TrackNumber == m_dwBDNavSwitchTo) {
				const __int64 pos = m_pFile->GetPos();
				CMpegSplitterFile::peshdr peshdr;
				if (h.payloadstart
						&& (!m_pFile->NextMpegStartCode(b, 4) || !m_pFile->ReadPES(peshdr, b, h.pid))) {
					m_pFile->Seek(h.next);
					return S_FALSE;
				}

				if (h.bytes > (m_pFile->GetPos() - pos)) {
					DWORD Flag = 0;
					if (auto s = m_pFile->m_streams[CMpegSplitterFile::stream_type::audio].GetStream(TrackNumber)) {
						if (s->codec == CMpegSplitterFile::stream_codec::AAC_RAW) {
							Flag = PACKET_AAC_RAW;
						}
					} else if (auto s = m_pFile->m_streams[CMpegSplitterFile::stream_type::subpic].GetStream(TrackNumber)) {
						if (s->codec == CMpegSplitterFile::stream_codec::TELETEXT) {
							Flag = m_tlxCurrentPage;
						}
					}

					const __int64 nBytes = h.bytes - (m_pFile->GetPos() - pos);
					hr = HandleMPEGPacket(TrackNumber, nBytes, peshdr, rtStartOffset, m_pFile->m_streamData[TrackNumber].usePTS, Flag);
				}
			}
		}

		m_pFile->Seek(h.next);
	} else if (m_pFile->m_type == MPEG_TYPES::mpeg_pva) {
		CMpegSplitterFile::pvahdr pvahdr;
		if (!m_pFile->ReadPVA(pvahdr)) {
			return S_FALSE;
		}

		const __int64 pos = m_pFile->GetPos();

		const DWORD TrackNumber = pvahdr.streamid;
		if (GetOutputPin(TrackNumber)) {
			hr = HandleMPEGPacket(TrackNumber, pvahdr.length, pvahdr, rtStartOffset, m_pFile->m_streamData[TrackNumber].usePTS);
		}

		m_pFile->Seek(pos + pvahdr.length);
	}

	return hr;
}

#define ReadBEdw(var) \
	f.Read(&((BYTE*)&var)[3], 1); \
	f.Read(&((BYTE*)&var)[2], 1); \
	f.Read(&((BYTE*)&var)[1], 1); \
	f.Read(&((BYTE*)&var)[0], 1); \

void CMpegSplitterFilter::HandleStream(CMpegSplitterFile::stream& s, CString fName, DWORD dwPictAspectRatioX, DWORD dwPictAspectRatioY, CStringA& palette)
{
	CMediaType mt = s.mt;

	// correct Aspect Ratio for DVD structure.
	if (s.mt.subtype == MEDIASUBTYPE_MPEG2_VIDEO && dwPictAspectRatioX && dwPictAspectRatioY) {
		VIDEOINFOHEADER2& vih2 = *(VIDEOINFOHEADER2*)s.mt.pbFormat;
		vih2.dwPictAspectRatioX = dwPictAspectRatioX;
		vih2.dwPictAspectRatioY = dwPictAspectRatioY;
	}

	// Add addition GUID for compatible with Cyberlink & Arcsoft VC1 Decoder
	if (mt.subtype == MEDIASUBTYPE_WVC1) {
		mt.subtype = MEDIASUBTYPE_WVC1_CYBERLINK;
		s.mts.push_back(mt);
		mt.subtype = MEDIASUBTYPE_WVC1_ARCSOFT;
		s.mts.push_back(mt);
	}

	// Add addition VobSub type
	if (mt.subtype == MEDIASUBTYPE_DVD_SUBPICTURE) {
		if (palette.IsEmpty()) {
			for (;;) {
				if (::PathFileExistsW(fName)) {
					CStringW fname = GetFileName(fName);
					if (!fname.Find(L"VTS_")) {
						fName = fName.Left(fName.ReverseFind('.') + 1);
						fName.TrimRight(L".0123456789") += L"0.ifo";

						if (::PathFileExistsW(fName)) {
							// read palette from .ifo file, code from CVobSubFile::ReadIfo()
							CFile f;
							if (!f.Open(fName, CFile::modeRead | CFile::typeBinary | CFile::shareDenyNone)) {
								break;
							}

							/* PGC1 */
							f.Seek(0xc0 + 0x0c, SEEK_SET);

							DWORD pos;
							ReadBEdw(pos);

							f.Seek(pos * 0x800 + 0x0c, CFile::begin);

							DWORD offset;
							ReadBEdw(offset);

							/* Subpic palette */
							f.Seek(pos * 0x800 + offset + 0xa4, CFile::begin);

							std::list<CStringA> sl;
							for (size_t i = 0; i < 16; i++) {
								BYTE y, u, v, tmp;

								f.Read(&tmp, 1);
								f.Read(&y, 1);
								f.Read(&u, 1);
								f.Read(&v, 1);

								y = (y - 16) * 255 / 219;

								BYTE r = (BYTE)std::clamp(1.0 * y + 1.4022 * (v - 128), 0.0, 255.0);
								BYTE g = (BYTE)std::clamp(1.0 * y - 0.3456 * (u - 128) - 0.7145 * (v - 128), 0.0, 255.0);
								BYTE b = (BYTE)std::clamp(1.0 * y + 1.7710 * (u - 128), 0.0, 255.0);

								CStringA str;
								str.Format("%02x%02x%02x", r, g, b);
								sl.push_back(str);
							}
							palette = Implode(sl, ',');

							f.Close();
						}
					}
				}

				break;
			}
		}

		// Get resolution for first video track
		int vid_width = 0;
		int vid_height = 0;
		if (!m_pFile->m_streams[CMpegSplitterFile::stream_type::video].empty()) {
			const auto& sVideo = m_pFile->m_streams[CMpegSplitterFile::stream_type::video].front();
			int arx, ary;
			ExtractDim(&sVideo.mt, vid_width, vid_height, arx, ary);
			UNREFERENCED_PARAMETER(arx);
			UNREFERENCED_PARAMETER(ary);
		}

		CStringA hdr = VobSubDefHeader(vid_width ? vid_width : 720, vid_height ? vid_height : 576, palette);

		mt.majortype     = MEDIATYPE_Subtitle;
		mt.subtype       = MEDIASUBTYPE_VOBSUB;
		mt.formattype    = FORMAT_SubtitleInfo;
		SUBTITLEINFO* si = (SUBTITLEINFO*)mt.AllocFormatBuffer(sizeof(SUBTITLEINFO) + hdr.GetLength());
		memset(si, 0, mt.FormatLength());
		si->dwOffset     = sizeof(SUBTITLEINFO);
		CStringA lang = m_pTI ? CStringA(m_pTI->GetTrackName(s.ps1id)) : CStringA("eng");
		strncpy_s(si->IsoLang, lang, std::size(si->IsoLang) - 1);
		memcpy(si + 1, (LPCSTR)hdr, hdr.GetLength());

		s.mts.push_back(mt);
	}

	if (mt.subtype == MEDIASUBTYPE_H264) {
		if (m_pFile->m_streams[CMpegSplitterFile::stream_type::video].size() == 1
				&& m_pFile->m_streams[CMpegSplitterFile::stream_type::stereo].size() == 1) {
			const auto& stereo = m_pFile->m_streams[CMpegSplitterFile::stream_type::stereo].front();
			s.mts.push_back(stereo.mt);

			m_bUseMVCExtension          = TRUE;
			m_dwMasterH264TrackNumber   = s;
			m_dwMVCExtensionTrackNumber = stereo;
		}

		if (SUCCEEDED(CreateAVCfromH264(&mt))) {
			s.mts.push_back(mt);
		}
	} else if (mt.subtype == MEDIASUBTYPE_AMVC) {
		s.mts.push_back(mt);
		s.mt.subtype = MEDIASUBTYPE_H264;
		if (SUCCEEDED(CreateAVCfromH264(&mt))) {
			s.mts.push_back(mt);
		}
	} else if (s.codec == CMpegSplitterFile::stream_codec::HEVC_DV_SECONDARY) {
		m_bHandleDVStream          = TRUE;
		m_dwMasterDVTrackNumber    = m_pFile->m_streams[CMpegSplitterFile::stream_type::video].front();
		m_dwSecondaryDVTrackNumber = s;
	}

	s.mts.push_back(s.mt);
}

CString CMpegSplitterFilter::FormatStreamName(const CMpegSplitterFile::stream& s, const CMpegSplitterFile::stream_type type)
{
	int nStream;
	const CHdmvClipInfo::Stream *pClipInfo;
	const CMpegSplitterFile::program *pProgram = m_pFile->FindProgram(s.pid, &nStream, &pClipInfo);
	const PES_STREAM_TYPE StreamType = pClipInfo ? pClipInfo->m_Type : pProgram ? pProgram->streams[nStream].type : INVALID;
	const wchar_t *pStreamName = StreamTypeToName(StreamType);

	CStringA iso_639_codes(s.iso_639_codes);
	if (m_pTI) {
		iso_639_codes = m_pTI->GetTrackName(s.ps1id);
	}

	CString FormatId;
	if (s.pid) {
		FormatId.Format(L"%04x", s.pid);
	} else if (s.pesid) {
		if (s.ps1id) {
			FormatId.Format(L"%02x - %02x", s.pesid, s.ps1id);
		} else {
			FormatId.Format(L"%02x", s.pesid);
		}
	}

	const CString name = CMpegSplitterFile::CStreamList::ToString(type);
	const CString FormatDesc = GetMediaTypeDesc(s.mts.empty() ? &s.mt : &s.mts[0], pClipInfo, StreamType, iso_639_codes);
	CString streamName;
	if (!FormatDesc.IsEmpty()) {
		streamName.Format(L"%s (%s)", FormatDesc, FormatId);
	} else if (pStreamName) {
		streamName.Format(L"%s - %s (%s)", name, pStreamName, FormatId);
	} else {
		streamName.Format(L"%s (%s)", name, FormatId);
	}

	if (s.tlxPage) {
		streamName.Delete(streamName.GetLength() - 1, 1);
		streamName.AppendFormat(L" - %03x)", s.tlxPage);
	}

	return streamName;
}

__int64 CMpegSplitterFilter::SeekBD(const REFERENCE_TIME rt)
{
	if (!m_sps.empty()) {
		const int i = range_bsearch(m_sps, rt);
		if (i >= 0) {
			return m_sps[i].fp;
		}
	}

	return -1;
}


// BDMenu: the libbluray navigation source (CBDNavReader in mpc-be) reports a virtual
// ...\BDMV\STREAM\<clip>.m2ts file name with the matching .clpi written next to it.
static CString GetBDNavSourceFileName(IAsyncReader* pAsyncReader, IBDNavSource** ppNav = nullptr)
{
	static const GUID CLSID_BDNavReader = { 0x6b1c2a51, 0x8e1f, 0x4c55, { 0x9d, 0x2b, 0xbd, 0x0a, 0x7e, 0x11, 0xc0, 0xde } };

	CString fn;
	CComQIPtr<IPin> pPin = pAsyncReader;
	if (!pPin) {
		return fn;
	}
	PIN_INFO pi = {};
	if (FAILED(pPin->QueryPinInfo(&pi)) || !pi.pFilter) {
		return fn;
	}
	CLSID clsid = GUID_NULL;
	if (SUCCEEDED(pi.pFilter->GetClassID(&clsid)) && clsid == CLSID_BDNavReader) {
		if (CComQIPtr<IFileSourceFilter> pFSF = pi.pFilter) {
			LPOLESTR name = nullptr;
			if (SUCCEEDED(pFSF->GetCurFile(&name, nullptr)) && name) {
				fn = name;
				CoTaskMemFree(name);
			}
		}
		if (ppNav) {
			CComQIPtr<IBDNavSource> pNav = pi.pFilter;
			*ppNav = pNav.Detach();
		}
	}
	pi.pFilter->Release();
	return fn;
}

HRESULT CMpegSplitterFilter::CreateOutputs(IAsyncReader* pAsyncReader)
{
	CheckPointer(pAsyncReader, E_POINTER);

	HRESULT hr = E_FAIL;

	m_bIsBD = m_ClipInfo.IsHdmv();

	if (!m_bIsBD) {
		CString partName = GetPartFilename(pAsyncReader);
		bool bBDNav = false;
		if (partName.IsEmpty()) {
			partName = GetBDNavSourceFileName(pAsyncReader, &m_pBDNavSource); // BDMenu: Blu-ray navigation source
			if (m_pBDNavSource) {
				m_nBDNavFlushGen = m_pBDNavSource->GetFlushGeneration(nullptr);
				m_bBDNavTiming = true;
			}
			bBDNav = !partName.IsEmpty();
		}
		ReadClipInfo(partName);
		if (bBDNav) {
			m_bIsBD = m_ClipInfo.IsHdmv();
		}
	}

	// BDMenu: navigation mode always has a subtitle pin (a "no subtitles" stream if the clip has none):
	// later clips with PG subtitles switch to them in the running graph
	m_pFile.reset(DNew CMpegSplitterFile(pAsyncReader, hr, m_ClipInfo, m_bIsBD, m_ForcedSub, m_AC3CoreOnly, m_SubEmptyPin || m_pBDNavSource != nullptr, m_bSupportMVCExtension));
	if (!m_pFile) {
		return E_OUTOFMEMORY;
	}
	if (FAILED(hr)) {
		m_pFile.reset();
		return hr;
	}
	m_pFile->SetBreakHandle(GetRequestHandle());

	if (m_rtMin && m_rtMax && m_rtMax > m_rtMin) {
		m_pFile->m_rtMin = m_rtMin;
		m_pFile->m_rtMax = m_rtMax;
	}

	REFERENCE_TIME rt_IfoDuration = 0;
	fraction_t     IfoASpect      = {};
	if (m_pFile->m_type == MPEG_TYPES::mpeg_ps && m_pInput) {
		if (CComQIPtr<IVTSReader> VTSReader = GetFilterFromPin(m_pInput->GetConnected())) {
			m_pTI = VTSReader;
			rt_IfoDuration = VTSReader->GetDuration();
			IfoASpect      = VTSReader->GetAspectRatio();
		}
	}

	int audio_sel	= 0;
	int subpic_sel	= 0;

#ifdef REGISTER_FILTER
	CString lang;
	std::list<CString> audioLangList;
	std::list<CString> subpicLangList;

	if (!m_AudioLanguageOrder.IsEmpty()) {
		int tPos = 0;
		lang = m_AudioLanguageOrder.Tokenize(L",; ", tPos).MakeLower();
		while (tPos != -1) {
			if (!lang.IsEmpty()) {
				audioLangList.push_back(lang);
			}
			lang = m_AudioLanguageOrder.Tokenize(L",; ", tPos).MakeLower();
		}
		if (!lang.IsEmpty()) {
			audioLangList.push_back(lang);
		}
	}

	if (!m_SubtitlesLanguageOrder.IsEmpty()) {
		int tPos = 0;
		lang = m_SubtitlesLanguageOrder.Tokenize(L",; ", tPos).MakeLower();
		while (tPos != -1) {
			if (!lang.IsEmpty()) {
				subpicLangList.push_back(lang);
			}
			lang = m_SubtitlesLanguageOrder.Tokenize(L",; ", tPos).MakeLower();
		}
		if (!lang.IsEmpty()) {
			subpicLangList.push_back(lang);
		}
	}

	for (int type = CMpegSplitterFile::stream_type::video; type <= CMpegSplitterFile::stream_type::subpic; type++) {
		int stream_idx	= 0;
		int Idx_audio	= 99;
		int Idx_subpic	= 99;

		for (const auto& s : m_pFile->m_streams[type]) {
			if (type == CMpegSplitterFile::stream_type::subpic && s.pid == NO_SUBTITLE_PID) {
				continue;
			};

			CString str = FormatStreamName(s, (CMpegSplitterFile::stream_type)type);
			CString str_tmp(str);
			str_tmp.MakeLower();
			if (type == CMpegSplitterFile::stream_type::audio) {
				CString audioStreamSelected;
				if (!audioLangList.empty()) {
					int idx = 0;
					for (const auto& audioLang : audioLangList) {
						if (-1 != str_tmp.Find(audioLang)) {
							if (idx < Idx_audio) {
								audioStreamSelected	= str;
								Idx_audio			= idx;
								break;
							}
						}
						idx++;
					}
				}
				if (!Idx_audio && !audioStreamSelected.IsEmpty()) {
					audio_sel = stream_idx;
					break;
				}
			} else if (type == CMpegSplitterFile::stream_type::subpic) {
				CString subpicStreamSelected;
				if (!subpicLangList.empty()) {
					int idx = 0;
					for (const auto& subpicLang : subpicLangList) {
						if (-1 != str_tmp.Find(subpicLang)) {
							if (idx < Idx_subpic) {
								subpicStreamSelected	= str;
								Idx_subpic				= idx;
								break;
							}
						}
						idx++;
					}
				}
				if (!Idx_subpic && !subpicStreamSelected.IsEmpty()) {
					subpic_sel = stream_idx;
					break;
				}
			}

			stream_idx++;
		}
	}
#endif

	CString fullName = GetPartFilename(pAsyncReader);
	if (fullName.IsEmpty()) {
		// trying to get file name from FileSource
		BeginEnumFilters(m_pGraph, pEF, pBF) {
			if (CComQIPtr<IFileSourceFilter> pFSF = pBF.p) {
				LPOLESTR pFN = nullptr;
				AM_MEDIA_TYPE mt;
				if (SUCCEEDED(pFSF->GetCurFile(&pFN, &mt)) && pFN && *pFN) {
					fullName = CString(pFN);
					CoTaskMemFree(pFN);
				}
				break;
			}
		}
		EndEnumFilters
	}

	CStringA palette;
	for (int type = CMpegSplitterFile::stream_type::video; type <= CMpegSplitterFile::stream_type::subpic; type++) {
		for (auto& s : m_pFile->m_streams[type]) {
			HandleStream(s, fullName, IfoASpect.num, IfoASpect.den, palette);
		}
	}

	auto& streams = m_pFile->m_streams[CMpegSplitterFile::stream_type::video];
	if (streams.size() == 2 && streams.back().codec == CMpegSplitterFile::stream_codec::HEVC_DV_SECONDARY) {
		// Remove Dolby Vision stream from streams list
		auto it = streams.begin(); ++it;
		streams.erase(it);
	}

	for (int type = CMpegSplitterFile::stream_type::video; type <= CMpegSplitterFile::stream_type::subpic; type++) {
		int stream_idx = 0;

		for (const auto& s : m_pFile->m_streams[type]) {
			CString str;

			if (type == CMpegSplitterFile::stream_type::subpic && s.pid == NO_SUBTITLE_PID) {
				str	= NO_SUBTITLE_NAME;
			} else {
				str = FormatStreamName(s, (CMpegSplitterFile::stream_type)type);
			}

			std::vector<CMediaType> mts;
			for(size_t i = 0; i < s.mts.size(); i++) {
				mts.push_back(s.mts[i]);
			}

			std::unique_ptr<CBaseSplitterOutputPin> pPinOut(DNew CMpegSplitterOutputPin(mts, (CMpegSplitterFile::stream_type)type, str, this, this, &hr));

			if (type == CMpegSplitterFile::stream_type::audio) {
				if (audio_sel == stream_idx && (S_OK == AddOutputPin(s, pPinOut))) {
					break;
				}
			} else if (type == CMpegSplitterFile::stream_type::subpic) {
				if (subpic_sel == stream_idx && (S_OK == AddOutputPin(s, pPinOut))) {
					m_tlxCurrentPage = s.tlxPage;
					break;
				}
			} else if (S_OK == AddOutputPin(s, pPinOut)) {
				break;
			}

			stream_idx++;
		}
	}

	m_rtNewStart = m_rtCurrent = 0;
	m_rtNewStop = m_rtStop = m_rtDuration = 0;

	m_length = m_pFile->GetLength();

	if (m_rtPlaylistDuration) {
		m_rtDuration = m_rtPlaylistDuration;
		m_nFlag &= ~PACKET_PTS_DISCONTINUITY;
	} else if (rt_IfoDuration) {
		m_rtDuration = rt_IfoDuration;
	} else if (!m_pFile->IsStreaming() && m_pFile->m_rate) {
		m_rtDuration = llMulDiv(m_length, UNITS, m_pFile->m_rate, 0);
	}

	m_rtNewStop = m_rtStop = m_rtDuration;

	if (!m_Items.empty()) {
		if (m_bUseMVCExtension) {
			SetProperty(L"STEREOSCOPIC3DMODE", m_MVC_Base_View_R_flag ? L"mvc_rl" : L"mvc_lr");

			// PG offsets
			const auto& Item = m_Items.begin();
			if (Item->m_pg_offset_sequence_id.size()) {
				std::list<BYTE> pg_offsets;
				for (const auto& pg_offset_id : Item->m_pg_offset_sequence_id) {
					if (pg_offset_id != 0xff) {
						pg_offsets.push_back(pg_offset_id);

						CString offset; offset.Format(L"%u", pg_offset_id);
						SetProperty(L"stereo_subtitle_offset_id", offset);
					}
				}

				if (pg_offsets.size()) {
					CString offsets;

					pg_offsets.sort();
					pg_offsets.unique();
					for (const auto& pg_offset : pg_offsets) {
						offsets.AppendFormat(L"%u,", pg_offset);
					}
					offsets.TrimRight(L',');

					SetProperty(L"stereo_subtitle_offset_ids", offsets);
				}
			}

			// IG offsets
			if (Item->m_ig_offset_sequence_id.size()) {
				std::list<BYTE> ig_offsets;
				for (const auto& ig_offset_id : Item->m_ig_offset_sequence_id) {
					if (ig_offset_id != 0xff) {
						ig_offsets.push_back(ig_offset_id);
					}
				}

				if (ig_offsets.size()) {
					CString offsets;

					ig_offsets.sort();
					ig_offsets.unique();
					for (const auto& ig_offset : ig_offsets) {
						offsets.AppendFormat(L"%u,", ig_offset);
					}
					offsets.TrimRight(L',');

					SetProperty(L"stereo_interactive_offset_ids", offsets);
				}
			}
		}

		for (const auto& Item : m_Items) {
			for (const auto& sps : Item.m_sps) {
				m_sps.emplace_back(Item.m_rtStartTime + sps.rt - Item.m_rtIn, Item.m_SizeIn + sps.fp);
			}
		}
	}

	return m_pOutputs.size() > 0 ? S_OK : E_FAIL;
}

STDMETHODIMP CMpegSplitterFilter::GetDuration(LONGLONG* pDuration)
{
	CheckPointer(m_pFile, VFW_E_NOT_CONNECTED);

	if (m_pFile->IsVariableSize() && m_length != m_pFile->GetLength()) {
		const REFERENCE_TIME rtDuration = UNITS * m_pFile->GetLength() / m_pFile->m_rate;
		if (llabs(rtDuration - m_rtDuration) >= UNITS) {
			m_rtNewStop = m_rtStop = m_rtDuration = rtDuration;
			NotifyEvent(EC_LENGTH_CHANGED, 0, 0);
		}

		m_length = m_pFile->GetLength();
	}

	return __super::GetDuration(pDuration);
}

bool CMpegSplitterFilter::DemuxInit()
{
	SetThreadName((DWORD)-1, "CMpegSplitterFilter");
	if (!m_pFile) {
		return false;
	}

	if (m_bUseMVCExtension) {
		if (IPin* pPin = dynamic_cast<IPin*>(GetOutputPin(m_dwMasterH264TrackNumber))) {
			CMediaType mt;
			if (SUCCEEDED(pPin->ConnectionMediaType(&mt))) {
				if (mt.subtype != MEDIASUBTYPE_AMVC) {
					m_bUseMVCExtension          = FALSE;
					m_dwMasterH264TrackNumber   = DWORD_MAX;
					m_dwMVCExtensionTrackNumber = DWORD_MAX;
				}
			}
		}

		if (!m_Items.empty()) {
			if (m_bUseMVCExtension) {
				m_sps.clear();
				for (auto& Item : m_Items) {
					Item.m_sps.clear();
				}
			} else {
				if (m_pSyncReader) {
					m_Items.clear();
					BuildPlaylist(m_fn, m_Items, FALSE);
					m_pSyncReader->ReOpen(m_Items);
					m_pSyncReader->SetPTSOffset(&m_pFile->m_rtPTSOffset);
					m_pFile->Refresh();
				}
			}
		}
	}

	return true;
}

#define SimpleSeek																		\
	__int64 nextPos;																	\
	const auto& masterStream = pMasterStream->front();									\
	REFERENCE_TIME rtPTS = m_pFile->NextPTS(masterStream, masterStream.codec, nextPos);	\
	if (rtPTS != INVALID_TIME) {														\
		m_rtStartOffset = m_pFile->m_rtMin + rtPTS - rt + UNITS;						\
	}																					\
	if (m_rtStartOffset > m_pFile->m_rtMax) {											\
		m_rtStartOffset = 0;															\
	}																					\

#define SeekPos(t) (__int64)(1.0 * t / m_rtDuration * len)

void CMpegSplitterFilter::DemuxSeek(REFERENCE_TIME rt)
{
	if (m_pFile->IsStreaming() || m_rtDuration <= 0) {
		return;
	}

	auto* pMasterStream = m_pFile->GetMasterStream();
	if (!pMasterStream) {
		ASSERT(0);
		return;
	}

	m_rtSeekOffset  = INVALID_TIME;
	m_rtStartOffset = 0;

	// BDMenu D-12: a seek / graph restart drops everything queued -- a pending audio switch takes effect now
	if (m_pBDNavSource) {
		BDNavCommitPendingAudioSwitch(L"seek / restart", false);
	}

	// BDMenu P-1 (2026-12-07): a seek abandons the clip the fill was computed for, but nothing used
	// to reset it -- m_rtBDNavSilenceNext kept the old position, so a seek made during a silent
	// clip could resume filling from where the previous clip ended. BDNavClipChange() already does
	// this, but it is not reached when the seek stays inside one clip. bRestoreType=false on
	// purpose: the clip decides the media type further down, and restoring the old type here could
	// hand the first post-seek packet the wrong one.
	// BDMenu H4 (2026-12-10): restore the type after all. A seek inside one clip does NOT go through
	// BDNavClipChange() ("clip N from byte ..." without "other streams"), so nothing else re-decides
	// the pin's type: with false the real DTS/AC3 after the seek went down tagged as the silence LPCM.
	// A clip change that follows still overrides this (it sets m_mtnew again).
	if (m_bBDNavSilenceFill) {
		std::lock_guard<std::recursive_mutex> lock(m_mtxBDNavStreams);
		BDNavStopAudioSilence(true);
	}

	m_MVCExtensionQueue.clear();
	m_MVCBaseQueue.clear();

	m_MasterDVStreamPacket.reset();

	if (rt == 0) {
		m_pFile->Seek(m_pFile->m_posMin);
	} else {
		const __int64 pos = SeekBD(rt);
		if (pos >= 0 && pos < (m_pFile->GetLength())) {
			m_pFile->Seek(pos);
			DLog(L"CMpegSplitterFilter::DemuxSeek() : BD seek - %I64d, position - %I64d", rt, m_pFile->GetPos());
			return;
		}

		const __int64 len          = m_pFile->GetLength();
		__int64 seekpos            = SeekPos(rt);
		__int64 minseekpos         = _I64_MIN;
		REFERENCE_TIME minseekrt   = INVALID_TIME;

		const REFERENCE_TIME rtmax = rt - UNITS;
		const REFERENCE_TIME rtmin = rtmax - UNITS/2;

		if (m_pFile->m_bPESPTSPresent) {
			for (const auto& stream : *pMasterStream) {
				CMpegSplitterFile::stream_codec codec = stream.codec;
				DWORD TrackNum = stream;

				CBaseSplitterOutputPin* pPin = GetOutputPin(TrackNum);
				if (pPin && pPin->IsConnected()) {
					if (TrackNum == m_dwMasterH264TrackNumber) {
						TrackNum = m_dwMVCExtensionTrackNumber;
						codec = CMpegSplitterFile::stream_codec::MVC;
					}

					m_pFile->Seek(seekpos);
					__int64 curpos = seekpos;

					double div = 1.0;
					__int64 nextPos;
					for (;;) {
						REFERENCE_TIME rtPTS = m_pFile->NextPTS(TrackNum, codec, nextPos);
						if (rtPTS != INVALID_TIME) {
							if (rtPTS < 0) {
								break;
							} else if (rtmin <= rtPTS && rtPTS < rtmax) {
								minseekrt = rtPTS;
								minseekpos = m_pFile->GetPos();

								if (codec == CMpegSplitterFile::stream_codec::MPEG
										|| codec == CMpegSplitterFile::stream_codec::H264) {
									const REFERENCE_TIME rtLimit = codec == CMpegSplitterFile::stream_codec::MPEG ? rt : rt - UNITS/2;
									while (m_pFile->GetRemaining()) {
										m_pFile->Seek(nextPos);
										rtPTS = m_pFile->NextPTS(TrackNum, codec, nextPos, TRUE, rtLimit);
										if (rtPTS > rtLimit || rtPTS == INVALID_TIME) {
											break;
										}
										minseekrt = rtPTS;
										minseekpos = m_pFile->GetPos();
									}
								}

								break;
							}
						}

						REFERENCE_TIME dt = rtPTS == INVALID_TIME ? rtPTS : rtPTS - rtmax;
						if (rtPTS < 0) {
							dt = 20 * UNITS / div;
						}
						dt /= div;
						div += 0.05;

						if (div >= 5.0) {
							break;
						}

						curpos -= SeekPos(dt);
						m_pFile->Seek(curpos);
					}
				}
			}
		}

		if (minseekpos != _I64_MIN) {
			DLog(L"CMpegSplitterFilter::DemuxSeek() : seek by timestamp, %I64d -> %I64d, position - %I64d", rt, minseekrt, minseekpos);
			seekpos = minseekpos;
			if (m_bIsBD) {
				m_rtSeekOffset = minseekrt;
			}
		} else {
			// simple seek by bitrate

			seekpos	= SeekPos(rt);
			m_pFile->Seek(seekpos);

			if (m_pFile->m_bPESPTSPresent) {
				SimpleSeek;
				if (rtPTS != INVALID_TIME) {
					seekpos = m_pFile->GetPos();
				}

				DLog(L"CMpegSplitterFilter::DemuxSeek() : seek by bitrate, %I64d -> %I64d, position - %I64d", rt, rtPTS, seekpos);
			}
		}

		m_pFile->Seek(seekpos);
	}
}

bool CMpegSplitterFilter::DemuxLoop()
{
	CMpegSplitterFile::CStreamList* pMasterStream = m_pFile->GetMasterStream();
	if (!pMasterStream) {
		ASSERT(0);
		return false;
	}

	REFERENCE_TIME rtStartOffset = m_rtStartOffset ? m_rtStartOffset : m_pFile->m_rtMin;
	m_rtGlobalPCRTimeStamp = INVALID_TIME;
	if (m_pBDNavSource) {
		if (m_nBDNavLoops++ > 0) {
			m_bBDNavRestart = true;   // stopped / seeked: the stream time restarts
		}
		CString m;
		m.Format(L"splitter: demux loop starts at byte %I64d, time base %.3f s", m_pFile->GetPos(), rtStartOffset / 1e7);
		OnBDNavLog(m);
	}

	HRESULT hr = S_OK;
	while (SUCCEEDED(hr) && !CheckRequest(nullptr)) {
		hr = DemuxNextPacket(rtStartOffset);

		// BDMenu D-12 fix (2026-12-09): execute a decided live audio switch here, at the outermost
		// level of the demux loop. DemuxNextPacket() has returned, so no reference into pPackets is
		// alive any more and the erase() done by BDNavApplyAudioSwitch() is safe.
		if (m_pBDNavSource) {
			BDNavApplyReadyAudioSwitch();
		}

		// BDMenu P-1: inside a clip that has no audio at all, keep the audio track's time line
		// continuous with silence (see MpegSplitter.h). No-op unless such a gap is detected.
		BDNavFillAudioSilence();

		if (m_pBDNavSource) {
			LONGLONG flushPos = 0;
			const LONG gen = m_pBDNavSource->GetFlushGeneration(&flushPos);
			if (gen != m_nBDNavFlushGen && m_pFile->GetPos() >= flushPos) {
				m_nBDNavFlushGen = gen;
				BDNavResync();
			}

			if (!m_nBDNavMarkArm) {
				LONG id = 0;
				LONGLONG mpos = 0;
				if (m_pBDNavSource->GetNextMarker(m_nBDNavMarkDone, &id, &mpos) == S_OK && m_pFile->GetPos() >= mpos) {
					m_BDNavMarkTagged.clear();
					m_rtBDNavMarkTime = INVALID_TIME;
					m_dwBDNavMarkTick = GetTickCount();
					m_nBDNavMarkArm = id;
				}
			} else {
				REFERENCE_TIME rt = m_rtBDNavMarkTime;
				if (rt == INVALID_TIME && GetTickCount() - m_dwBDNavMarkTick > 3000) {
					CRefTime now; // no timed packet came through: estimate
					rt = SUCCEEDED(StreamTime(now)) ? now.m_time + 5000000 : 0;
					OnBDNavLog(L"splitter: time marker not reached by a timed packet within 3 s -> estimated");
				}
				if (rt != INVALID_TIME) {
					m_pBDNavSource->SetMarkerTime(m_nBDNavMarkArm, rt);
					m_nBDNavMarkDone = m_nBDNavMarkArm;
					m_nBDNavMarkArm = 0;
				}
			}

			if (!m_nBDNavClipArm) {
				WCHAR clip[MAX_PATH] = {};
				LONG id = 0;
				LONGLONG cpos = 0;
				if (m_pBDNavSource->GetNextClipChange(m_nBDNavClipDone, &id, &cpos, clip, MAX_PATH) == S_OK) {
					m_nBDNavClipArm  = id;
					m_llBDNavClipPos = cpos;
					m_strBDNavClip   = clip;
					m_bBDNavClipCrossed = false;
				}
			}
			if (m_nBDNavClipArm && m_pFile->GetPos() >= m_llBDNavClipPos) {
				if (!m_bBDNavClipCrossed) {
					m_bBDNavClipCrossed = true;
					const LONG e = InterlockedIncrement(&m_nBDNavEpochSeq);   // packets from here on belong to the next clip
					if (m_nBDNavTraceBudget > 0) {
						m_nBDNavTraceBudget--;
						CString m;
						m.Format(L"splitter: clip %ld from byte %I64d (boundary at %I64d%s)", e, m_pFile->GetPos(), m_llBDNavClipPos,
							m_strBDNavClip.IsEmpty() ? L"" : L", other streams");
						OnBDNavLog(m);
					}
				}
				if (m_strBDNavClip.IsEmpty()) {
					// clip boundary / disc seek without other streams: time stamps only
					m_nBDNavClipDone = m_nBDNavClipArm;
					m_nBDNavClipArm  = 0;
				} else {
					std::unique_lock<std::recursive_mutex> lock(m_mtxBDNavStreams, std::try_to_lock);
					if (lock.owns_lock()) {
						const HRESULT hrClip = BDNavClipChange(m_strBDNavClip);
						m_pBDNavSource->ClipChangeDone(m_nBDNavClipArm, hrClip);
						m_nBDNavClipDone = m_nBDNavClipArm;
						m_nBDNavClipArm  = 0;
					}
				}
			}
		}

		if (FAILED(m_pFile->GetLastReadError())) {
			break;
		}
	}

	if (m_pBDNavSource && !CheckRequest(nullptr)) {
		CString m;
		m.Format(L"splitter: demux loop ended at byte %I64d (hr 0x%08x, read 0x%08x)", m_pFile->GetPos(), hr, m_pFile->GetLastReadError());
		OnBDNavLog(m);
		// diagnostics: a track's pending CPacket in pPackets is only known to be COMPLETE once the
		// next frame's PES header arrives for that track (HandleMPEGPacket delivers the PREVIOUS
		// packet at that point) -- for the very last frame before this loop ends there is no "next"
		// header, so completeness is never actually confirmed; the flush loop right below delivers it
		// anyway purely because bSyncPoint (set from the PES header at creation, not from completeness)
		// is true. If the BD-Nav clip boundary happens to fall a few TS packets before this video
		// access unit's last bytes were actually read, this is exactly the one frame whose size nothing
		// else ever double-checks -- a plausible, concrete cause for a decode-level artifact (e.g. a
		// smeared/stretched frame) right at a clip's end. Logging size here (not changing behavior) is
		// the first step to confirm or rule this out: compare against this track's otherwise-typical
		// frame size on a future recurrence of the "stretched text" report.
		for (const auto& pPacket : pPackets) {
			const auto& p = pPacket.second;
			if (!p) {
				continue;
			}
			const bool bVideo = m_pFile->m_streams[CMpegSplitterFile::stream_type::video].GetStream(p->TrackNumber) != nullptr;
			CString m2;
			m2.Format(L"splitter: pending packet on track %u%s at loop end: %zu bytes, sync=%d%s",
				p->TrackNumber, bVideo ? L" (video)" : L"", p->size(), (int)p->bSyncPoint,
				(p->bSyncPoint && GetOutputPin(p->TrackNumber)) ? L" -> will be flushed" : L" -> dropped");
			OnBDNavLog(m2);
		}
	}

	// BDMenu D-12 fix (2026-12-09): settle a pending live audio switch before this loop. The loop walks
	// pPackets with a range-for and hands every entry to DeliverPacket(); a switch applied inside that
	// call used to erase from the very container being iterated (iterator invalidation).
	if (m_pBDNavSource) {
		BDNavCommitPendingAudioSwitch(L"demux loop end", false);
	}

	for (auto& pPacket : pPackets) {
		auto& p = pPacket.second;
		if (p && p->bSyncPoint && GetOutputPin(p->TrackNumber)) {
			DeliverPacket(std::move(p));
		}
	}
	pPackets.clear();

	return true;
}

static bool IsBDAudioType(const PES_STREAM_TYPE t)
{
	switch (t) {
		case AUDIO_STREAM_MPEG1: case AUDIO_STREAM_MPEG2: case AUDIO_STREAM_LPCM: case AUDIO_STREAM_AC3:
		case AUDIO_STREAM_DTS: case AUDIO_STREAM_AC3_TRUE_HD: case AUDIO_STREAM_AC3_PLUS: case AUDIO_STREAM_DTS_HD:
		case AUDIO_STREAM_DTS_HD_MASTER_AUDIO: case AUDIO_STREAM_EAC3:
			return true;
		default:
			return false;
	}
}

// BDMenu P-1 (audio gap fill): keep the audio pin fed with silence while the disc plays a clip that
// has no audio at all, so the audio renderer's clock advances normally instead of jumping forward by
// the hole's length. See MpegSplitter.h for the full reasoning and the log evidence.
void CMpegSplitterFilter::BDNavFillAudioSilence()
{
	if (!m_pBDNavSource || !m_bBDNavTiming || !m_pFile) {
		return;
	}

	// the audio pin that is connected right now (the disc may switch it in-band)
	DWORD aPid = 0;
	{
		std::lock_guard<std::recursive_mutex> lock(m_mtxBDNavStreams);
		for (const auto& s : m_pFile->m_streams[CMpegSplitterFile::stream_type::audio]) {
			if (GetOutputPin(s)) {
				aPid = s;
				break;
			}
		}
	}
	if (!aPid) {
		return;
	}

	const REFERENCE_TIME vNow = m_rtBDNavLastVideo;
	if (vNow == INVALID_TIME) {
		return;
	}

	if (!m_bBDNavSilenceFill) {
		const auto it = m_BDNavTrackLastRT.find(aPid);
		if (it == m_BDNavTrackLastRT.end()) {
			return;
		}

		// Detect a clip that has NO audio at all. Comparing "audio behind video" in TIME is wrong:
		// the demuxer reads ahead in byte order, so video routinely sits a few hundred ms ahead of
		// audio during perfectly normal playback (confirmed: gap 0.667 s with the real audio packet
		// arriving 32 ms later). What is unambiguous is the CLIP the two tracks are in: video has
		// already entered a newer clip while audio still sits in an older one, and stays there.
		DWORD vPid = 0;
		{
			std::lock_guard<std::recursive_mutex> lock(m_mtxBDNavStreams);
			for (const auto& s : m_pFile->m_streams[CMpegSplitterFile::stream_type::video]) {
				if (GetOutputPin(s)) {
					vPid = s;
					break;
				}
			}
		}
		if (!vPid) {
			return;
		}
		const auto itV = m_BDNavTrackSeq.find(vPid);
		const auto itA = m_BDNavTrackSeq.find(aPid);
		if (itV == m_BDNavTrackSeq.end() || itA == m_BDNavTrackSeq.end() || itV->second <= itA->second) {
			m_dwBDNavGapTick = 0;   // both tracks in the same clip: nothing to fill
			return;
		}

		// Require the gap to persist: a clip boundary is crossed by video first and by audio a
		// little later even when the next clip DOES have audio, so only a sustained difference
		// means the clip genuinely has no audio track.
		// 2026-12-06 (2nd revision): the window is bounded from ABOVE by the demuxer itself, not
		// chosen freely. Measured on 纵横四海 23:47: the demuxer enters the audio-less intro clip at
		// 38.968 and races through the whole 15.6 s to the next clip by 39.741 -- 773 ms of wall
		// clock. A 1000 ms confirmation therefore never matured: the counter was cleared by
		// BDNavClipChange before the window elapsed, no silence was ever fed, and the intro flashed
		// past again in 2.7 s (P-1 regression). 300 ms fires at 39.268, still 473 ms before the clip
		// ends. Do not raise this without re-measuring that race on 纵横四海.
		// The 300 ms window does let normal cross-clip jitter through (measured 0.332 / 0.348 s),
		// which costs two media-type switches; with kLead now at 64 ms the overshoot that used to
		// accompany it (0.544 s) is bounded to 64 ms, so the false trigger is harmless by design.
		const DWORD now = ::GetTickCount();
		if (!m_dwBDNavGapTick) {
			m_dwBDNavGapTick = now;
			return;
		}
		if (now - m_dwBDNavGapTick < 300) {
			return;
		}

		const REFERENCE_TIME aLast = it->second;

		CBaseSplitterOutputPin* pPin = GetOutputPin(aPid);
		if (!pPin || !pPin->IsConnected()) {
			return;
		}
		m_mtBDNavAudioOrig = pPin->CurrentMediaType();
		m_bBDNavAudioOrigValid = (m_mtBDNavAudioOrig.majortype != GUID_NULL);

		m_bBDNavSilenceFill  = true;
		m_dwBDNavSilencePid  = aPid;
		m_rtBDNavSilenceNext = aLast;
		m_rtBDNavSilenceFrom = aLast;
		m_bBDNavFillLimitLogged = false;

		// Switch the pin to HDMV LPCM: all-zero PCM is valid silence in that format, so no
		// encoder-side frame (AC3/DTS/...) has to be synthesised. Same media type the silent
		// placeholder stream uses (MpegSplitterFile.cpp: AddPlaceholderAudioStream()).
		CMediaType mt;
		mt.majortype  = MEDIATYPE_Audio;
		mt.subtype    = MEDIASUBTYPE_HDMV_LPCM_AUDIO;
		mt.formattype = FORMAT_WaveFormatEx;
		WAVEFORMATEX_HDMV_LPCM* wfe = (WAVEFORMATEX_HDMV_LPCM*)mt.AllocFormatBuffer(sizeof(WAVEFORMATEX_HDMV_LPCM));
		memset(wfe, 0, sizeof(WAVEFORMATEX_HDMV_LPCM));
		wfe->wFormatTag      = WAVE_FORMAT_PCM;
		wfe->nChannels       = 2;
		wfe->nSamplesPerSec  = 48000;
		wfe->wBitsPerSample  = 16;
		wfe->nBlockAlign     = wfe->nChannels * wfe->wBitsPerSample / 8;
		wfe->nAvgBytesPerSec = wfe->nSamplesPerSec * wfe->nBlockAlign;
		wfe->channel_conf    = 3; // stereo (FL, FR), same as the placeholder stream
		wfe->cbSize          = sizeof(WAVEFORMATEX_HDMV_LPCM) - sizeof(WAVEFORMATEX);
		SetNewMediaType(aPid, mt);

		if (m_nBDNavSilenceLogs < 20) {
			m_nBDNavSilenceLogs++;
			CString m;
			m.Format(L"splitter: audio gap detected (video %.3f s, audio %.3f s, gap %.3f s) -> filling silence on pid %u",
				vNow / 1e7, aLast / 1e7, (vNow - aLast) / 1e7, aPid);
			OnBDNavLog(m);
		}
	}

	if (!m_bBDNavSilenceFill) {
		return;   // nothing detected above: do not pay for StreamTime() on every demux iteration
	}

	// How far the fill may run ahead.
	// EXPERIMENT F1 (2026-12-07, user-approved): this was playPos + 64 ms, and that limit made the
	// fill a NO-OP on every disc whose audio-less clip is raced through faster than playback can
	// reach the audio track's last timestamp. Measured 纵横四海: the fill starts at aLast = 0.960 s
	// while playPos is still ~0.4 s, so "next + 32 ms <= playPos + 64 ms" is never true and ZERO
	// packets are delivered -- bdnav.log says "filled to 0.960 s" on 21:20, 23:47 and 00:23, three
	// times, silently. With DirectSound that was invisible (its clock is wall-clock driven, so the
	// intro was paced at 1x without any silence); with MPC Audio Renderer it is fatal: the clock has
	// no audio to follow, stalls, then jumps the whole hole at the clip boundary and flushes 373
	// frames in 1.2 s. The fill therefore has to cover the audio-less CLIP, and vNow is the position
	// that is guaranteed to be inside that clip -- it is how far video has been read, and the clip
	// boundary caps it. kLead is gone on purpose: with vNow the limit is the clip end, not playback.
	REFERENCE_TIME playPos = INVALID_TIME;
	{
		CRefTime tPlay;
		if (SUCCEEDED(StreamTime(tPlay))) {
			playPos = tPlay.m_time;
		}
	}
	REFERENCE_TIME fillLimit = vNow;
	constexpr REFERENCE_TIME kMaxBurst = 200000000;   // 20 s: sanity cap, a broken disc must not loop forever
	if (fillLimit > m_rtBDNavSilenceNext + kMaxBurst) {
		fillLimit = m_rtBDNavSilenceNext + kMaxBurst;
	}
	if (fillLimit < m_rtBDNavSilenceNext) {
		fillLimit = m_rtBDNavSilenceNext;   // never fill backwards
	}

	// F1 diagnostic: one line per activation showing what bounded the fill. If the intro black
	// screen of 坑 9 comes back, this is the line that says why.
	if (!m_bBDNavFillLimitLogged && m_nBDNavSilenceLogs < 20) {
		m_bBDNavFillLimitLogged = true;
		CString sPos;
		if (playPos == INVALID_TIME) {
			sPos = L"invalid";
		} else {
			sPos.Format(L"%.3f s", playPos / 1e7);
		}
		CString m;
		m.Format(L"splitter: silence fill bound: from %.3f s, playPos %s, vNow %.3f s, limit %.3f s",
			m_rtBDNavSilenceFrom / 1e7, (LPCWSTR)sPos, vNow / 1e7, fillLimit / 1e7);
		OnBDNavLog(m);
	}

	// 32 ms of 48 kHz stereo 16 bit per packet (AC3 frame duration, so the step matches the
	// codec the track normally carries)
	constexpr REFERENCE_TIME kDur   = 320000;
	constexpr UINT           kBytes = 1536 * 2 * 2;
	int guard = 0;
	// F1: was 50 (1.6 s per call). The demuxer can cross the whole audio-less clip in 331 ms
	// (measured 00:23: detection 31.434 -> clip change 31.765), which is far too short to reach
	// 15.6 s at 1.6 s per call -- the hole would only be partly filled and the rest would still
	// jump. 600 packets = 19.2 s, one clip's worth, and fillLimit caps it at the clip end anyway.
	while (m_rtBDNavSilenceNext + kDur <= fillLimit && guard++ < 600) {
		std::unique_ptr<CPacket> p(DNew CPacket());
		p->TrackNumber    = m_dwBDNavSilencePid;
		p->rtStart        = m_rtBDNavSilenceNext;
		p->rtStop         = m_rtBDNavSilenceNext + kDur;
		p->bSyncPoint     = TRUE;
		p->bBDNavSilence  = true;   // already final stream time: no m_rtStart shift, no re-timing
		p->SetCount(kBytes);
		memset(p->data(), 0, kBytes);
		m_rtBDNavSilenceNext += kDur;
		DeliverPacket(std::move(p));
	}
}

void CMpegSplitterFilter::BDNavStopAudioSilence(bool bRestoreType, REFERENCE_TIME rtReal)
{
	if (!m_bBDNavSilenceFill) {
		return;
	}
	const DWORD aPid = m_dwBDNavSilencePid;
	const REFERENCE_TIME rtFilledTo = m_rtBDNavSilenceNext;

	// Top the fill up to exactly the real packet's time stamp: the audio renderer then sees a
	// contiguous sample stream instead of a small forward gap (which would still make it nudge
	// its reference clock).
	constexpr REFERENCE_TIME kDur   = 320000;
	constexpr UINT           kBytes = 1536 * 2 * 2;
	int guard = 0;
	while (rtReal != INVALID_TIME && m_rtBDNavSilenceNext + kDur <= rtReal && guard++ < 50) {
		std::unique_ptr<CPacket> p(DNew CPacket());
		p->TrackNumber    = aPid;
		p->rtStart        = m_rtBDNavSilenceNext;
		p->rtStop         = m_rtBDNavSilenceNext + kDur;
		p->bSyncPoint     = TRUE;
		p->bBDNavSilence  = true;
		p->SetCount(kBytes);
		memset(p->data(), 0, kBytes);
		m_rtBDNavSilenceNext += kDur;
		DeliverPacket(std::move(p));
	}

	m_bBDNavSilenceFill  = false;
	m_dwBDNavSilencePid  = 0;
	m_dwBDNavGapTick     = 0;
	m_rtBDNavSilenceNext = INVALID_TIME;

	if (bRestoreType && m_bBDNavAudioOrigValid && aPid) {
		SetNewMediaType(aPid, m_mtBDNavAudioOrig);
	}
	m_bBDNavAudioOrigValid = false;

	if (m_nBDNavSilenceLogs < 20) {
		m_nBDNavSilenceLogs++;
		CString m;
		m.Format(L"splitter: audio gap fill stopped (pid %u, filled to %.3f s, real packet at %.3f s), media type restored",
			aPid, rtFilledTo / 1e7, rtReal == INVALID_TIME ? -1.0 : rtReal / 1e7);
		OnBDNavLog(m);
	}
}

void CMpegSplitterFilter::OnBDNavAudioPacket(DWORD pid, REFERENCE_TIME rt)
{
	if (m_bBDNavSilenceFill && pid == m_dwBDNavSilencePid) {
		BDNavStopAudioSilence(true, rt);
	}
}

HRESULT CMpegSplitterFilter::BDNavClipChange(const CString& clipInfo)
{
	// BDMenu, demux thread, m_mtxBDNavStreams held. The file position is the first byte of the new clip:
	// the video codec is the same (the navigation rebuilds the graph otherwise); audio / subtitle streams
	// are taken from the clip info, audio streams with another coding type are detected in the new data
	// and the playing audio pin switches its decoder with an in-band media type.
	using st = CMpegSplitterFile::stream_type;
	const DWORD t0 = GetTickCount();

	// BDMenu D-12: the clip change decides the audio pin from the current pin map -- apply a pending
	// live audio switch first (its queued packets belong to the old clip and are delivered as such)
	BDNavCommitPendingAudioSwitch(L"clip change", true);

	// BDMenu P-1: stop any silence fill before touching the audio pin. This function decides and
	// sets the audio media type further down; a fill still running at that moment would deliver
	// LPCM silence tagged with the NEW type (m_mtnew applies to the next packet on that pin).
	if (m_bBDNavSilenceFill) {
		BDNavStopAudioSilence(false);
	}

	CHdmvClipInfo ci;
	if (FAILED(ci.ReadInfo(clipInfo)) || !ci.IsHdmv()) {
		OnBDNavLog(L"splitter: clip change: cannot read the clip info " + clipInfo);
		return E_FAIL;
	}

	auto& audio = m_pFile->m_streams[st::audio];
	auto& subs  = m_pFile->m_streams[st::subpic];

	DWORD activeAudio = 0, activeSub = 0;
	for (const auto& s : audio) {
		if (GetOutputPin(s)) {
			activeAudio = s;
			break;
		}
	}
	for (const auto& s : subs) {
		if (GetOutputPin(s)) {
			activeSub = s;
			break;
		}
	}

	std::map<WORD, PES_STREAM_TYPE> oldType;
	for (const auto& cs : m_ClipInfo.GetStreams()) {
		oldType[(WORD)cs.m_PID] = cs.m_Type;
	}
	m_ClipInfo = ci;   // m_pFile refers to the same object

	// audio: unchanged PID + coding type -> keep the stream (and its media types), the others are detected
	std::vector<WORD> detect;
	CMpegSplitterFile::CStreamList newAudio;
	for (const auto& cs : m_ClipInfo.GetStreams()) {
		if (!IsBDAudioType(cs.m_Type)) {
			continue;
		}
		const WORD pid = (WORD)cs.m_PID;
		const auto* s = audio.GetStream(pid);
		const auto it = oldType.find(pid);
		if (s && it != oldType.end() && it->second == cs.m_Type) {
			newAudio.push_back(*s);
		} else {
			detect.push_back(pid);
		}
	}
	audio = newAudio;
	// BDMenu: do NOT re-add the placeholder here even if `audio` is temporarily empty at this point.
	// Tried that for the (never tested) "consecutive silent clips" edge case; it broke the main case
	// instead: a re-added placeholder keeps the same PID as the real new audio PID detection below has
	// not resolved yet, so the activeAudio lookup further down (by PID) finds this fresh placeholder
	// again instead of the just-detected real stream, and the switch attempt fails against the real
	// decoder (confirmed in bdnav.log on 倩女幽魂: "the audio decoder does not accept ... (ffff)").
	// If the new clip truly has no real audio either, this function falls through to "no audio stream
	// found in the new clip" below and returns E_FAIL, which OnClipChangeDone() turns into a safe
	// RequestRebuild() -- an acceptable fallback for that untested scenario, not a crash or stall.

	CStringA palette;
	if (!detect.empty()) {
		for (const auto pid : detect) {
			auto& sd = m_pFile->m_streamData[pid];
			sd.codec  = CMpegSplitterFile::stream_codec::NONE;
			sd.usePTS = TRUE;   // Blu-ray streams always have time stamps (as found when opening)
		}
		// scan the new data as the navigation produces it (it reads ahead without limits meanwhile).
		// Only data that is there is read (64 KB read cache + margin): a still menu produces no more data
		// and a blocking read would hold the stream lock (UI thread) -> at most 1 s / 6 MB
		const __int64 pos = m_pFile->GetPos();
		const __int64 limit = pos + 6 * 1024 * 1024;
		constexpr __int64 kMargin = 160 * 1024;
		m_pBDNavSource->SetDetecting(TRUE);
		__int64 scan = pos;
		bool bReset = true, bFound = false;
		const DWORD tScan = GetTickCount();
		while (!bFound && scan < limit && GetTickCount() - tScan < 1000 && !CheckRequest(nullptr)) {
			const __int64 avail = m_pBDNavSource->GetAvailableBytes();
			const __int64 stop = std::min(limit, avail - kMargin);
			if (stop - scan < 32 * 1024) {
				Sleep(2);
				continue;
			}
			bFound = m_pFile->BDNavDetectStreams(detect, scan, stop, bReset);
			bReset = false;
			scan = std::max(stop, m_pFile->GetPos());
		}
		m_pBDNavSource->SetDetecting(FALSE);
		// BDMenu P5 -> P6 prep (2026-12-06, 纵横四海 missing-intro follow-up): this detection scan is
		// exempt from both the old and new read-ahead throttles (SetDetecting(TRUE) above) because the
		// splitter needs to freely read ahead to identify the stream format -- but on a short intro clip
		// (e.g. Once a Thief, ~15.6 s / ~1.5 MB) that exemption can by itself cover the disc's entire
		// intro without either throttle ever having a chance to apply. Log how much this scan actually
		// used (wall-clock time and bytes) so the next round can tell, with real numbers instead of a
		// guess, how far below the "at most 1 s / 6 MB" cap it usually finishes, and design a safe way to
		// bound it without breaking format detection.
		if (m_pBDNavSource) {
			CString mScan;
			mScan.Format(L"splitter: detect scan used %u ms, %.1f KB (found=%d)",
				::GetTickCount() - tScan, (scan - pos) / 1024.0, (int)bFound);
			OnBDNavLog(mScan);
		}
		m_pFile->Seek(pos);
		for (auto& s : audio) {
			if (s.mts.empty()) {
				HandleStream(s, CString(), 0, 0, palette);
			}
		}
	}

	// PG subtitles: from the clip info (no data needed), the empty "no subtitles" stream stays
	CMpegSplitterFile::CStreamList newSubs;
	for (const auto& s : subs) {
		if (s.pid == NO_SUBTITLE_PID) {
			newSubs.push_back(s);
		}
	}
	subs = newSubs;
	int nPG = 0;
	for (const auto& cs : m_ClipInfo.GetStreams()) {
		if (cs.m_Type == PRESENTATION_GRAPHICS_STREAM) {
			m_pFile->AddHdmvPGStream((WORD)cs.m_PID, cs.m_LanguageCode);
			nPG++;
		}
	}
	for (auto& s : subs) {
		if (s.mts.empty()) {
			HandleStream(s, CString(), 0, 0, palette);
		}
	}
	if (activeSub && !subs.GetStream(activeSub)) {
		const CMpegSplitterFile::stream* to = subs.GetStream(NO_SUBTITLE_PID);
		if (!to && !subs.empty()) {
			to = &subs.front();
		}
		if (to) {
			RenameOutputPin(activeSub, *to, to->mts, FALSE);
		}
	}

	// the playing audio pin
	CString audioLog = L"audio unchanged";
	if (activeAudio) {
		const CMpegSplitterFile::stream* to = audio.GetStream(activeAudio);
		if (!to && !audio.empty()) {
			to = &audio.front();   // the PID is not in the new clip: first stream (the disc selection follows)
		}
		CBaseSplitterOutputPin* pPin = GetOutputPin(activeAudio);
		if (!to || !pPin) {
			OnBDNavLog(L"splitter: clip change: no audio stream found in the new clip");
			return E_FAIL;
		}
		const CMediaType cur = pPin->CurrentMediaType();
		if (to->pid != activeAudio || to->mt.subtype != cur.subtype) {
			const CMediaType* pmt = nullptr;
			CString rejectLog;
			if (CComQIPtr<IPin> pPinTo = pPin->GetConnected()) {
				int idx = 0;
				for (const auto& mt : to->mts) {
					const HRESULT hrQA = pPinTo->QueryAccept(&mt);
					if (S_OK == hrQA) {
						pmt = &mt;
						break;
					}
					// BDMenu diagnostic (untested transition: placeholder -> first real audio stream):
					// dump exactly what was offered and why the connected pin declined it.
					PIN_INFO pi = {};
					CString toName = L"?";
					if (pPinTo->QueryPinInfo(&pi) == S_OK && pi.pFilter) {
						FILTER_INFO fi = {};
						if (pi.pFilter->QueryFilterInfo(&fi) == S_OK) {
							toName = fi.achName;
							if (fi.pGraph) { fi.pGraph->Release(); }
						}
						pi.pFilter->Release();
					}
					rejectLog.AppendFormat(L" [mts[%d]: subtype=%s formattype=%s cbFormat=%u -> %s rejected hr=0x%08x]",
						idx, CStringFromGUID(mt.subtype).GetString(), CStringFromGUID(mt.formattype).GetString(), mt.cbFormat, toName.GetString(), hrQA);
					idx++;
				}
			}
			const CString name = FormatStreamName(*to, st::audio);
			if (!pmt) {
				CString curDesc;
				curDesc.AppendFormat(L"current pin type: subtype=%s formattype=%s cbFormat=%u",
					CStringFromGUID(cur.subtype).GetString(), CStringFromGUID(cur.formattype).GetString(), cur.cbFormat);
				OnBDNavLog(L"splitter: clip change: the audio decoder does not accept " + name + L"; " + curDesc + rejectLog);
				return E_FAIL;
			}
			// BDMenu D-9 (2026-12-08, measurement): what the old clip actually handed downstream last
			{
				CString m3;
				m3.Format(L"splitter: last audio packets before clip change (%d):", m_d9RingCount);
				for (int i = 0; i < m_d9RingCount; i++) {
					CString t;
					t.Format(L" [%.3f-%.3f s, %u B, sync %d]",
						m_d9Ring[i].rtStart == INVALID_TIME ? -1.0 : m_d9Ring[i].rtStart / 1e7,
						m_d9Ring[i].rtStop == INVALID_TIME ? -1.0 : m_d9Ring[i].rtStop / 1e7,
						m_d9Ring[i].size, (int)m_d9Ring[i].sync);
					m3 += t;
				}
				OnBDNavLog(m3);
			}
			// the last packet of the old clip goes out with the old type
			auto it = pPackets.find(activeAudio);
			if (it != pPackets.end() && it->second) {
				// BDMenu D-9 (2026-12-08, measurement): the pending old-clip packet is delivered only
				// when it is a sync point; otherwise it is dropped. A dropped frame is about the size of
				// the hole measured between the intro's audio end (26.187 s) and the menu clip's start
				// (26.228 s) -- 41 ms. Record what is actually pending before touching the rule.
				{
					CString m2;
					m2.Format(L"splitter: clip change: pending audio pts %.3f s, stop %.3f s, %u bytes, sync %d -> %s",
						it->second->rtStart == INVALID_TIME ? -1.0 : it->second->rtStart / 1e7,
						it->second->rtStop == INVALID_TIME ? -1.0 : it->second->rtStop / 1e7,
						(unsigned)it->second->size(),
						(int)it->second->bSyncPoint,
						it->second->bSyncPoint ? L"delivered" : L"dropped");
					OnBDNavLog(m2);
				}
				if (it->second->bSyncPoint) {
					DeliverPacket(std::move(it->second));
				}
				it->second.reset();
			}
			if (to->pid != activeAudio) {
				RenameOutputPin(activeAudio, *to, to->mts, FALSE);
			} else {
				SetNewMediaType(activeAudio, *pmt);
			}
			audioLog = L"audio decoder switched to " + name;
		}
	}

	CString m;
	m.Format(L"splitter: clip change applied in the running graph (%u ms): %s; %u audio / %d PG streams",
		GetTickCount() - t0, audioLog.GetString(), (unsigned)audio.size(), nPG);
	if (!detect.empty()) {
		CString miss;
		for (const auto pid : detect) {
			if (!audio.Find(pid)) {
				miss.AppendFormat(L" %04x", pid);
			}
		}
		if (!miss.IsEmpty()) {
			m += L"; not found in the data:" + miss;
		}
	}
	OnBDNavLog(m);
	return S_OK;
}

void CMpegSplitterFilter::BDNavResync()
{
	// BDMenu: the disc jumped (user action). Drop everything that is queued for the old
	// position and continue the new data at the current playback time.
	// BDMenu D-12: a pending live audio switch takes effect now, its queue belongs to the old position
	// BDMenu H4 (2026-12-10): a disc jump abandons a running silence fill too -- its next time stamp
	// belongs to the old position. Restore the real type first, then let a pending switch rename.
	if (m_bBDNavSilenceFill) {
		BDNavStopAudioSilence(true);
	}
	BDNavCommitPendingAudioSwitch(L"disc jump", false);

	pPackets.clear();
	m_MVCExtensionQueue.clear();
	m_MVCBaseQueue.clear();
	m_MasterDVStreamPacket.reset();
	m_rtGlobalPCRTimeStamp = INVALID_TIME;

	DeliverBeginFlush();
	DeliverEndFlush();

	REFERENCE_TIME target = 0;
	CRefTime now;
	if (SUCCEEDED(StreamTime(now))) {
		target = now.m_time + 2000000; // 200 ms lead
	}
	if (target < 0) {
		target = 0;
	}
	m_rtResyncTo = target;
	m_rtBDNavLastOut = INVALID_TIME;
	m_rtBDNavLastVideo = INVALID_TIME;
	m_bDiscontinuitySent.clear();
	m_BDNavMarkTagged.clear();

	for (const auto pPin : m_pActivePins) {
		pPin->DeliverNewSegment(m_rtStart, m_rtStop, m_dRate);
	}

	DLog(L"CMpegSplitterFilter::BDNavResync() : flushed, new data at stream time %I64d", target);
}

void CMpegSplitterFilter::BDNavRequestAudioSwitch(DWORD from, DWORD to, const std::vector<CMediaType>& mts)
{
	// BDMenu D-12, Enable() (UI thread, m_mtxBDNavStreams held): only record the request
	CString m;
	{
		CAutoLock lock(&m_csBDNavSwitch);
		// BDMenu D-12 fix (2026-12-09): a switch that is decided but not yet executed already owns the
		// pin's target. A request arriving in that window has to start from that target -- the pin
		// itself still carries the old track, so reading it here would produce a wrong 'from'.
		if (m_pBDNavSwitchReady) {
			if (m_pBDNavSwitchReady->to == to) {
				return;   // the decided switch already goes there
			}
			from = m_pBDNavSwitchReady->to;
		}
		if (m_pBDNavSwitch) {
			if (m_pBDNavSwitch->to == to) {
				return;   // already requested
			}
			// a second request before the first one took effect: the pin still carries the first 'from'
			from = m_pBDNavSwitch->from;
			m_pBDNavSwitch.reset();
			m_dwBDNavSwitchTo = DWORD_MAX;
			if (from == to) {
				m.Format(L"splitter: audio switch back to %04x before the pending one took effect -> cancelled", to);
			}
		}
		if (m.IsEmpty()) {
			auto s = std::make_unique<BDNavAudioSwitch>();
			s->from = from;
			s->to   = to;
			s->mts  = mts;
			s->tick = GetTickCount();
			m_pBDNavSwitch = std::move(s);
			m_dwBDNavSwitchTo = to;
			m.Format(L"splitter: audio switch %04x -> %04x requested, applied at a time stamp", from, to);
		}
	}
	OnBDNavLog(m);
}

bool CMpegSplitterFilter::BDNavAudioSwitchPacket(std::unique_ptr<CPacket>& p)
{
	// BDMenu D-12, demux thread. Raw time stamps (before BDNavTimePacket) of the two tracks compare
	// directly as long as both belong to the same clip.
	// BDMenu H7 (2026-12-10): synthetic silence carries final stream times, not raw ones -- it must
	// not take part in the raw time comparison below (it passes through untouched).
	if (p->bBDNavSilence) {
		return false;
	}
	constexpr REFERENCE_TIME kStale = 2 * UNITS;   // a new-track packet this far from the old track: left over
	LPCWSTR reason = nullptr;
	bool bConsumed = false;
	{
		CAutoLock lock(&m_csBDNavSwitch);
		BDNavAudioSwitch* s = m_pBDNavSwitch.get();
		if (!s) {
			return false;
		}
		const DWORD track = p->TrackNumber;
		const REFERENCE_TIME rt = p->rtStart;
		if (track == s->from || track == s->to) {
			if (s->epoch < 0) {
				s->epoch = p->nBDNavEpoch;
			} else if (p->nBDNavEpoch != s->epoch) {
				reason = L"clip boundary";   // time stamps of two clips cannot be compared: switch here
			}
		}
		if (!reason && track == s->from) {
			if (s->mode == 2) {
				bConsumed = true;   // the new track takes over at rtSwitch, the old one is no longer needed
			} else if (s->mode == 1 && rt != INVALID_TIME && rt >= s->rtSwitch) {
				bConsumed = true;   // the old track reached the new one
				reason = L"old track reached the new one";
			} else {
				if (rt != INVALID_TIME) {
					s->rtOldLast = rt;
				}
				if (s->mode == 1) {
					s->nOldAfter++;
				}
			}
		} else if (!reason && track == s->to) {
			bConsumed = true;
			if (s->mode == 0) {
				if (rt != INVALID_TIME
						&& (s->rtOldLast == INVALID_TIME || std::abs(rt - s->rtOldLast) < kStale)) {
					s->rtNewFirst = rt;
					if (s->rtOldLast == INVALID_TIME || rt > s->rtOldLast) {
						s->mode = 1;   // new track is ahead: the old one plays on up to it
						s->rtSwitch = rt;
						s->queue.emplace_back(std::move(p));
					} else {
						s->mode = 2;   // new track lags: stop the old one, skip the new one forward to it
						s->rtSwitch = s->rtOldLast;
						s->nNewSkipped++;
					}
				} else {
					s->nNewSkipped++;   // untimed start or a left-over packet from an earlier time
				}
			} else if (s->mode == 1) {
				s->queue.emplace_back(std::move(p));
				if (s->queue.size() > 512) {
					reason = L"queue limit";
				}
			} else {
				if (rt != INVALID_TIME && rt > s->rtSwitch) {
					s->queue.emplace_back(std::move(p));
					reason = L"new track caught up";
				} else {
					s->nNewSkipped++;
				}
			}
		}
		if (!reason && GetTickCount() - s->tick > 3000) {
			reason = L"timeout";   // e.g. the new track has no data here: behave as before
		}
		if (reason) {
			// BDMenu D-12 fix (2026-12-09): do NOT apply the switch here. The caller is
			// HandleMPEGPacket(), which still holds "std::unique_ptr<CPacket>& p = pPackets[...]" and
			// writes to it right after this returns; applying here would erase that very entry. Hand the
			// switch over to the demux loop instead, where no such reference exists.
			s->reason = reason;
			m_pBDNavSwitchReady = std::move(m_pBDNavSwitch);
			m_dwBDNavSwitchTo = DWORD_MAX;
		}
	}
	return bConsumed;
}

void CMpegSplitterFilter::BDNavApplyAudioSwitch(std::unique_ptr<BDNavAudioSwitch> s, LPCWSTR reason, bool bDeliverQueue)
{
	// BDMenu D-12, demux thread: the actual switch -- same in-band media type change as before
	// BDMenu H7 (2026-12-10): a fill on the old pid would keep tagging packets with a pid that no longer
	// owns the pin; stop it (the rename below sets the new track's type), detection restarts on 'to'.
	if (m_bBDNavSilenceFill && m_dwBDNavSilencePid == s->from) {
		BDNavStopAudioSilence(false);
	}
	const HRESULT hr = RenameOutputPin(s->from, s->to, s->mts, FALSE);
	// a partly assembled old-track packet would come out with a stale time stamp on a later switch back
	pPackets.erase(s->from);
	m_d9AudioPid.erase(s->from);
	m_d9AudioPid.erase(s->to);

	REFERENCE_TIME rtFirst = INVALID_TIME;
	unsigned nDelivered = 0;
	const unsigned nQueued = (unsigned)s->queue.size();
	if (bDeliverQueue && SUCCEEDED(hr)) {
		for (auto& q : s->queue) {
			if (rtFirst == INVALID_TIME) {
				rtFirst = q->rtStart;
			}
			__super::DeliverPacket(std::move(q));
			nDelivered++;
		}
	}
	s->queue.clear();

	CString m;
	if (rtFirst != INVALID_TIME && s->rtOldLast != INVALID_TIME) {
		m.Format(L"splitter: audio switch %04x -> %04x applied (%s) after %u ms: old track ran on %d packets, new track skipped %d, delivered %u/%u queued; old last %.3f s, new first %.3f s (new %+.0f ms after old)%s",
			s->from, s->to, reason, GetTickCount() - s->tick, s->nOldAfter, s->nNewSkipped, nDelivered, nQueued,
			s->rtOldLast / 1e7, rtFirst / 1e7, (rtFirst - s->rtOldLast) / 1e4,
			SUCCEEDED(hr) ? L"" : L", rename FAILED");
	} else {
		m.Format(L"splitter: audio switch %04x -> %04x applied (%s) after %u ms: old track ran on %d packets, new track skipped %d, delivered %u/%u queued%s",
			s->from, s->to, reason, GetTickCount() - s->tick, s->nOldAfter, s->nNewSkipped, nDelivered, nQueued,
			SUCCEEDED(hr) ? L"" : L", rename FAILED");
	}
	OnBDNavLog(m);
}

void CMpegSplitterFilter::BDNavApplyReadyAudioSwitch()
{
	// BDMenu D-12 fix (2026-12-09), demux thread: the only place a deferred switch is executed from.
	// Called at the outermost level of DemuxLoop(), i.e. after DemuxNextPacket() has returned, so the
	// "pPackets[...]" reference held by HandleMPEGPacket() is out of scope and the erase() inside
	// BDNavApplyAudioSwitch() can no longer free memory that is still being written to.
	std::unique_ptr<BDNavAudioSwitch> s;
	{
		CAutoLock lock(&m_csBDNavSwitch);
		s = std::move(m_pBDNavSwitchReady);
	}
	if (s) {
		LPCWSTR reason = s->reason;
		BDNavApplyAudioSwitch(std::move(s), reason, true);
	}
}

void CMpegSplitterFilter::BDNavCommitPendingAudioSwitch(LPCWSTR reason, bool bDeliverQueue)
{
	// BDMenu D-12, demux thread
	// a decided switch is executed first: the pending one was requested later, so its 'from' assumes
	// the pin the ready one is about to create
	BDNavApplyReadyAudioSwitch();

	std::unique_ptr<BDNavAudioSwitch> s;
	{
		CAutoLock lock(&m_csBDNavSwitch);
		s = std::move(m_pBDNavSwitch);
		m_dwBDNavSwitchTo = DWORD_MAX;
	}
	if (s) {
		BDNavApplyAudioSwitch(std::move(s), reason, bDeliverQueue);
	}
}

bool CMpegSplitterFilter::BuildPlaylist(LPCWSTR pszFileName, CHdmvClipInfo::CPlaylist& Items, BOOL bReadMVCExtension/* = TRUE*/)
{
	m_rtPlaylistDuration = 0;

	const bool res = SUCCEEDED(m_ClipInfo.ReadPlaylist(pszFileName, m_rtPlaylistDuration, Items, bReadMVCExtension && m_bSupportMVCExtension, TRUE, &m_MVC_Base_View_R_flag));
	if (res && !Items.empty()) {
		m_rtMin = Items.begin()->m_rtIn;
		REFERENCE_TIME rtDur = 0;

		for (const auto& Item : Items) {
			rtDur += Item.Duration();
		}

		m_rtMax = m_rtMin + rtDur;
	}

	return res;
}

bool CMpegSplitterFilter::BuildChapters(LPCWSTR pszFileName, CHdmvClipInfo::CPlaylist& PlaylistItems, CHdmvClipInfo::CPlaylistChapter& Items)
{
	return SUCCEEDED(m_ClipInfo.ReadChapters(pszFileName, PlaylistItems, Items)) ? true : false;
}

// IAMStreamSelect

// BDMenu: the silent placeholder audio stream (AddPlaceholderAudioStream()) is never exposed in the
// audio track menu / IAMStreamSelect enumeration; these two helpers skip over it consistently in
// Count() / Info() / Enable() below so indices stay in sync across all three.
static int VisibleStreamCount(const CMpegSplitterFile::CStreamList& streams)
{
	return (int)std::count_if(streams.cbegin(), streams.cend(), [](const CMpegSplitterFile::stream& s) {
		return !s.bPlaceholder;
	});
}

static const CMpegSplitterFile::stream* NthVisibleStream(const CMpegSplitterFile::CStreamList& streams, int n)
{
	for (const auto& s : streams) {
		if (s.bPlaceholder) {
			continue;
		}
		if (n-- == 0) {
			return &s;
		}
	}
	return nullptr;
}

STDMETHODIMP CMpegSplitterFilter::Count(DWORD* pcStreams)
{
	CheckPointer(pcStreams, E_POINTER);
	std::lock_guard<std::recursive_mutex> lockStreams(m_mtxBDNavStreams);

	*pcStreams = 0;

	for (int i = CMpegSplitterFile::stream_type::video; i <= CMpegSplitterFile::stream_type::subpic; i++) {
		(*pcStreams) += VisibleStreamCount(m_pFile->m_streams[i]);
	}

	if (m_pFile->m_programs.GetValidCount() > 1) {
		(*pcStreams) += m_pFile->m_programs.GetValidCount();
	}

	return S_OK;
}

STDMETHODIMP CMpegSplitterFilter::Enable(long lIndex, DWORD dwFlags)
{
	if (!(dwFlags & AMSTREAMSELECTENABLE_ENABLE)) {
		return E_NOTIMPL;
	}
	// the demux thread only try-locks (clip change), so holding this while stopping the graph is safe
	std::lock_guard<std::recursive_mutex> lockStreams(m_mtxBDNavStreams);

	if (m_pFile->m_programs.GetValidCount() > 1) {
		auto& programs = m_pFile->m_programs;

		if (lIndex < (long)programs.GetValidCount()) {
			int j = 0;
			for (const auto& program : programs) {
				const auto& streams = program.second.streams;

				if (j == lIndex) {
					for (const auto& stream : streams) {
						long index = programs.GetValidCount();
						for (int type = CMpegSplitterFile::stream_type::video; type < CMpegSplitterFile::stream_type::subpic; type++) {
							for (const auto& s : m_pFile->m_streams[type]) {
								if (s.pid == stream.pid) {
									Enable(index, dwFlags);
								}
								index++;
							}
						}
					}
					break;
				}
				j++;
			}

			return S_OK;
		}

		lIndex -= programs.GetValidCount();
	}

	for (int type = CMpegSplitterFile::stream_type::video, j = 0; type <= CMpegSplitterFile::stream_type::subpic; type++) {
		auto& streams = m_pFile->m_streams[type];

		const int cnt = VisibleStreamCount(streams);

		if (lIndex >= j && lIndex < j + cnt) {
			lIndex -= j;

			const auto* pTo = NthVisibleStream(streams, (int)lIndex);
			if (!pTo) {
				return E_UNEXPECTED;
			}

			CMpegSplitterFile::stream to = *pTo;

			for (const auto& from : streams) {
				if (!GetOutputPin(from)
						|| (from.codec == CMpegSplitterFile::stream_codec::TELETEXT && from.tlxPage != m_tlxCurrentPage)) {
					continue;
				}

				if (from == to && from.tlxPage == to.tlxPage) {
					return S_OK;
				}

				if (m_pBDNavSource && to.codec != CMpegSplitterFile::stream_codec::TELETEXT) {
					// BDMenu: the navigation stream cannot be restarted (Stop/Run would reset the stream time
					// and lose the position): switch the pin to the new PID while running if the downstream
					// filter accepts the new type without a reconnection (e.g. PGS -> PGS, same audio codec)
					bool bAccept = false;
					if (auto* pPin = GetOutputPin(from)) {
						if (CComQIPtr<IPin> pPinTo = pPin->GetConnected()) {
							for (auto& mt : to.mts) {
								if (S_OK == pPinTo->QueryAccept(&mt)) {
									bAccept = true;
									break;
								}
							}
						}
					}
					if (bAccept) {
						if (type == CMpegSplitterFile::stream_type::audio) {
							// BDMenu D-12: audio switches at a time stamp, not at the current byte position
							// (the tracks are multiplexed with different lead -> a byte switch leaves a hole)
							BDNavRequestAudioSwitch(from, to, to.mts);
							return S_OK;
						}
						const HRESULT hr2 = RenameOutputPin(from, to, to.mts, FALSE);
						DLog(L"CMpegSplitterFilter::Enable() : BDNav live switch %u -> %u, hr = 0x%08x", (DWORD)from, (DWORD)to, hr2);
						return hr2;
					}
				}

				CComQIPtr<IMediaControl> pMC(m_pGraph);
				OAFilterState fs = -1;
				if(pMC) {
					pMC->GetState(100, &fs);
					pMC->Stop();
				}
				Lock();

				if (type == CMpegSplitterFile::stream_type::subpic && to.mts.size() == 1 && to.mts[0].subtype == MEDIASUBTYPE_DVD_SUBPICTURE) {
					for (const auto& s_src : streams) {
						if (s_src != to && s_src.mts.size() == 2 && s_src.mts[0].subtype == MEDIASUBTYPE_VOBSUB) {
							to.mts.insert(to.mts.begin(), s_src.mts[0]);
							break;
						}
					}
				}

				HRESULT hr = RenameOutputPin(from, to, to.mts, type == CMpegSplitterFile::stream_type::subpic);

				Unlock();
				if (pMC) {
					if(fs == State_Running) {
						pMC->Run();
					} else if (fs == State_Paused) {
						pMC->Pause();
					}
				}

				if (FAILED(hr)) {
					return hr;
				}

				if (type == CMpegSplitterFile::stream_type::subpic) {
					m_tlxCurrentPage = 0;
					if (to.codec == CMpegSplitterFile::stream_codec::TELETEXT) {
						m_tlxCurrentPage = to.tlxPage;
					}
				}

				return S_OK;
			}
		}

		j += cnt;
	}

	return S_FALSE;
}

STDMETHODIMP CMpegSplitterFilter::Info(long lIndex, AM_MEDIA_TYPE** ppmt, DWORD* pdwFlags, LCID* plcid, DWORD* pdwGroup, WCHAR** ppszName, IUnknown** ppObject, IUnknown** ppUnk)
{
	std::lock_guard<std::recursive_mutex> lockStreams(m_mtxBDNavStreams);
	if (m_pFile->m_programs.GetValidCount() > 1) {
		auto& programs = m_pFile->m_programs;
		if (lIndex < (long)programs.GetValidCount()) {
			int type = -1;
			for (type = CMpegSplitterFile::stream_type::video; type <= CMpegSplitterFile::stream_type::subpic; type++) {
				if (m_pFile->m_streams[type].size()) {
					break;
				}
			}

			WORD pidEnabled = -1;
			if (type == CMpegSplitterFile::stream_type::video
					|| type == CMpegSplitterFile::stream_type::audio) {
				const auto& streams = m_pFile->m_streams[type];
				for (const auto& s : streams) {
					if (GetOutputPin(s)) {
						if (s.codec == CMpegSplitterFile::stream_codec::TELETEXT
							&& s.tlxPage != m_tlxCurrentPage) {
						} else {
							pidEnabled = s;
							break;
						}
					}
				}
			}

			int j = 0;
			for (const auto& program : programs) {
				const auto& p = program.second;

				if (j == lIndex) {
					if (ppmt) {
						*ppmt = nullptr;
					}
					if (pdwFlags) {
						*pdwFlags = 0;

						for (const auto& stream : p.streams) {
							if (stream.pid == pidEnabled) {
								*pdwFlags = AMSTREAMSELECTINFO_ENABLED | AMSTREAMSELECTINFO_EXCLUSIVE;
								break;
							}
						}
					}
					if (plcid) {
						*plcid = 0;
					}
					if (pdwGroup) {
						*pdwGroup = 0x67458F;
					}
					if (ppObject) {
						*ppObject = nullptr;
					}
					if (ppUnk) {
						*ppUnk = nullptr;
					}
					if (ppszName) {
						CString str;
						if (p.name.IsEmpty()) {
							str.Format(L"Program - %u", p.program_number);
						} else {
							str = p.name;
						}

						*ppszName = (WCHAR*)CoTaskMemAlloc((str.GetLength() + 1) * sizeof(WCHAR));
						if (*ppszName == nullptr) {
							return E_OUTOFMEMORY;
						}

						wcscpy_s(*ppszName, str.GetLength() + 1, str);
					}
					return S_OK;
				}
				j++;
			}

			return S_OK;
		}
		lIndex -= programs.GetValidCount();
	}

	for (int type = CMpegSplitterFile::stream_type::video, j = 0; type <= CMpegSplitterFile::stream_type::subpic; type++) {
		auto& streams = m_pFile->m_streams[type];

		const int cnt = VisibleStreamCount(streams);

		if (lIndex >= j && lIndex < j + cnt) {
			lIndex -= j;

			const auto* pVisible = NthVisibleStream(streams, (int)lIndex);
			if (!pVisible) {
				return E_UNEXPECTED;
			}

			CMpegSplitterFile::stream s = *pVisible;
			const auto pStream = m_ClipInfo.FindStream(s.pid);

			if (ppmt) {
				*ppmt = CreateMediaType(&s.mts[0]);
			}
			if (pdwFlags) {
				*pdwFlags = GetOutputPin(s) ? (AMSTREAMSELECTINFO_ENABLED | AMSTREAMSELECTINFO_EXCLUSIVE) : 0;
				// BDMenu D-12: a deferred audio switch already counts as the selection (the player reads it
				// back to sync the disc; reporting the old track for those few hundred ms would switch back)
				const DWORD swTo = m_dwBDNavSwitchTo;
				if (swTo != DWORD_MAX && type == CMpegSplitterFile::stream_type::audio) {
					*pdwFlags = ((DWORD)s == swTo) ? (AMSTREAMSELECTINFO_ENABLED | AMSTREAMSELECTINFO_EXCLUSIVE) : 0;
				}
				if (s.codec == CMpegSplitterFile::stream_codec::TELETEXT
						&& s.tlxPage != m_tlxCurrentPage) {
					*pdwFlags = 0;
				};

			}
			if (plcid) {
				*plcid = pStream ? pStream->m_LCID : ISO6392ToLcid(s.iso_639_codes);
			}
			if (pdwGroup) {
				*pdwGroup = type;
			}
			if (ppObject) {
				*ppObject = nullptr;
			}
			if (ppUnk) {
				*ppUnk = nullptr;
			}

			if (ppszName) {
				CString str;

				if (type == CMpegSplitterFile::stream_type::subpic && s.pid == NO_SUBTITLE_PID) {
					str = NO_SUBTITLE_NAME;
					if (plcid) {
						*plcid = (LCID)LCID_NOSUBTITLES;
					}
				} else {
					str = FormatStreamName(s, (CMpegSplitterFile::stream_type)type);
				}

				*ppszName = (WCHAR*)CoTaskMemAlloc((str.GetLength() + 1) * sizeof(WCHAR));
				if (*ppszName == nullptr) {
					return E_OUTOFMEMORY;
				}

				wcscpy_s(*ppszName, str.GetLength() + 1, str);
			}

			return S_OK;
		}

		j += cnt;
	}

	return S_FALSE;
}

// ISpecifyPropertyPages2

STDMETHODIMP CMpegSplitterFilter::GetPages(CAUUID* pPages)
{
	CheckPointer(pPages, E_POINTER);

	pPages->cElems = 1;
	pPages->pElems = (GUID*)CoTaskMemAlloc(sizeof(GUID) * pPages->cElems);
	pPages->pElems[0] = __uuidof(CMpegSplitterSettingsWnd);

	return S_OK;
}

STDMETHODIMP CMpegSplitterFilter::CreatePage(const GUID& guid, IPropertyPage** ppPage)
{
	CheckPointer(ppPage, E_POINTER);

	if (*ppPage != nullptr) {
		return E_INVALIDARG;
	}

	HRESULT hr;

	if (guid == __uuidof(CMpegSplitterSettingsWnd)) {
		(*ppPage = DNew CInternalPropertyPageTempl<CMpegSplitterSettingsWnd>(nullptr, &hr))->AddRef();
	}

	return *ppPage ? S_OK : E_FAIL;
}

// IMpegSplitterFilter
STDMETHODIMP CMpegSplitterFilter::Apply()
{
#ifdef REGISTER_FILTER
	CRegKey key;
	if (ERROR_SUCCESS == key.Create(HKEY_CURRENT_USER, OPT_REGKEY_MPEGSplit)) {
		key.SetStringValue(OPT_AudioLangOrder, m_AudioLanguageOrder);
		key.SetStringValue(OPT_SubLangOrder, m_SubtitlesLanguageOrder);
		key.SetDWORDValue(OPT_ForcedSub, m_ForcedSub);
		key.SetDWORDValue(OPT_AC3CoreOnly, m_AC3CoreOnly);
		key.SetDWORDValue(OPT_SubEmptyOutput, m_SubEmptyPin);
		key.SetDWORDValue(OPT_SupportMVC, m_bSupportMVCExtension);
	}
#else
	CProfile& profile = AfxGetProfile();
	profile.WriteBool(OPT_SECTION_MPEGSplit, OPT_ForcedSub, m_ForcedSub);
	profile.WriteInt(OPT_SECTION_MPEGSplit, OPT_AC3CoreOnly, m_AC3CoreOnly);
	profile.WriteBool(OPT_SECTION_MPEGSplit, OPT_SubEmptyOutput, m_SubEmptyPin);
	profile.WriteBool(OPT_SECTION_MPEGSplit, OPT_SupportMVC, m_bSupportMVCExtension);
#endif

	return S_OK;
}

#ifdef REGISTER_FILTER
STDMETHODIMP CMpegSplitterFilter::SetAudioLanguageOrder(WCHAR *nValue)
{
	CAutoLock cAutoLock(&m_csProps);
	m_AudioLanguageOrder = nValue;
	return S_OK;
}

STDMETHODIMP_(WCHAR *) CMpegSplitterFilter::GetAudioLanguageOrder()
{
	CAutoLock cAutoLock(&m_csProps);
	return m_AudioLanguageOrder.GetBuffer();
}

STDMETHODIMP CMpegSplitterFilter::SetSubtitlesLanguageOrder(WCHAR *nValue)
{
	CAutoLock cAutoLock(&m_csProps);
	m_SubtitlesLanguageOrder = nValue;
	return S_OK;
}

STDMETHODIMP_(WCHAR *) CMpegSplitterFilter::GetSubtitlesLanguageOrder()
{
	CAutoLock cAutoLock(&m_csProps);
	return m_SubtitlesLanguageOrder.GetBuffer();
}
#endif

STDMETHODIMP CMpegSplitterFilter::SetForcedSub(BOOL nValue)
{
	CAutoLock cAutoLock(&m_csProps);
	m_ForcedSub = !!nValue;
	return S_OK;
}

STDMETHODIMP_(BOOL) CMpegSplitterFilter::GetForcedSub()
{
	CAutoLock cAutoLock(&m_csProps);
	return m_ForcedSub;
}

STDMETHODIMP CMpegSplitterFilter::SetTrueHD(int nValue)
{
	CAutoLock cAutoLock(&m_csProps);
	m_AC3CoreOnly = nValue;
	return S_OK;
}

STDMETHODIMP_(int) CMpegSplitterFilter::GetTrueHD()
{
	CAutoLock cAutoLock(&m_csProps);
	return m_AC3CoreOnly;
}

STDMETHODIMP CMpegSplitterFilter::SetSubEmptyPin(BOOL nValue)
{
	CAutoLock cAutoLock(&m_csProps);
	m_SubEmptyPin = !!nValue;
	return S_OK;
}

STDMETHODIMP_(BOOL) CMpegSplitterFilter::GetSubEmptyPin()
{
	CAutoLock cAutoLock(&m_csProps);
	return m_SubEmptyPin;
}

STDMETHODIMP CMpegSplitterFilter::SetSupportMVCExtension(BOOL nValue)
{
	CAutoLock cAutoLock(&m_csProps);
	m_bSupportMVCExtension = !!nValue;
	return S_OK;
}

STDMETHODIMP_(BOOL) CMpegSplitterFilter::GetSupportMVCExtension()
{
	CAutoLock cAutoLock(&m_csProps);
	return m_bSupportMVCExtension;
}

// IKeyFrameInfo

STDMETHODIMP CMpegSplitterFilter::GetKeyFrameCount(UINT& nKFs)
{
	CheckPointer(m_pFile, E_UNEXPECTED);
	nKFs = m_sps.size();
	return S_OK;
}

STDMETHODIMP CMpegSplitterFilter::GetKeyFrames(const GUID* pFormat, REFERENCE_TIME* pKFs, UINT& nKFs)
{
	CheckPointer(pFormat, E_POINTER);
	CheckPointer(pKFs, E_POINTER);
	CheckPointer(m_pFile, E_UNEXPECTED);

	if (*pFormat != TIME_FORMAT_MEDIA_TIME) {
		return E_INVALIDARG;
	}

	for (nKFs = 0; nKFs < m_sps.size(); nKFs++) {
		pKFs[nKFs] = m_sps[nKFs].rt;
	}

	return S_OK;
}

// IExFilterInfo

STDMETHODIMP CMpegSplitterFilter::GetPropertyInt(LPCSTR field, int* value)
{
	CheckPointer(value, E_POINTER);

	if (!strcmp(field, "VIDEO_PIXEL_FORMAT")) {
		if (m_pFile && m_pFile->m_pix_fmt != -1) {
			*value = m_pFile->m_pix_fmt;
			return S_OK;
		}
		return E_ABORT;
	}

	return E_INVALIDARG;
}

//
// CMpegSourceFilter
//

CMpegSourceFilter::CMpegSourceFilter(LPUNKNOWN pUnk, HRESULT* phr, const CLSID& clsid)
	: CMpegSplitterFilter(pUnk, phr, clsid)
{
	m_pInput.reset();
}

//
// CMpegSplitterOutputPin
//

CMpegSplitterOutputPin::CMpegSplitterOutputPin(std::vector<CMediaType>& mts, CMpegSplitterFile::stream_type type, LPCWSTR pName, CBaseFilter* pFilter, CCritSec* pLock, HRESULT* phr)
	: CBaseSplitterParserOutputPin(mts, pName, pFilter, pLock, phr)
	, m_type(type)
{
}

HRESULT CMpegSplitterOutputPin::CheckMediaType(const CMediaType* pmt)
{
	std::vector<CMediaType> mts;
	(static_cast<CMpegSplitterFilter*>(m_pFilter))->GetMediaTypes(m_type, mts);
	const auto it = std::find(mts.cbegin(), mts.cend(), *pmt);
	if (it != mts.cend()) {
		return S_OK;
	}

	return E_INVALIDARG;
}

HRESULT CMpegSplitterOutputPin::DeliverNewSegment(REFERENCE_TIME tStart, REFERENCE_TIME tStop, double dRate)
{
	if (m_SubtitleType) {
		m_bNeedNextSubtitle = false;
	}

	return __super::DeliverNewSegment(tStart, tStop, dRate);
}

HRESULT CMpegSplitterOutputPin::QueuePacket(std::unique_ptr<CPacket> p)
{
	if (!ThreadExists()) {
		return S_FALSE;
	}

	bool force_packet = false;

	if (m_SubtitleType == hdmvsub) {
		if (p && p->size() >= 3) {
			int segtype = p->data()[0];
			//int unitsize = p->GetData()[1] << 8 | p->GetData()[2];
			//if (segtype == 22) Log2File(L"");
			//Log2File(L"segtype %3d, unitsize %5d, time %4.3f", segtype, unitsize, p->rtStart/10000000.0);

			if (segtype == 22) {
				// this is first packet of HDMV sub, set standart mode
				m_bNeedNextSubtitle = false;
				force_packet = true; // but send this packet anyway
			}
			else if (segtype == 21) {
				// this is picture packet, force next HDMV sub
				m_bNeedNextSubtitle = true;
			}
		}
	}
	else if (m_SubtitleType == dvbsub) {
		if (p && p->size() >= 6) {
			BYTE* pos = p->data();
			BYTE* end = pos + p->size();

			while (pos + 6 < end) {
				if (*pos++ == 0x0F) {
					int segtype = *pos++;
					pos += 2;
					int seglength = _byteswap_ushort(GETU16(pos));
					pos += 2 + seglength;

					if (segtype == 0x14) { // first "display" segment
						force_packet = m_bNeedNextSubtitle;
						m_bNeedNextSubtitle = false;
					}
					else if (segtype == 0x13) { // "object" segment
						m_bNeedNextSubtitle = true;
					}
				}
			}
		}
	}

	if (S_OK == m_hrDeliver && (force_packet || ((CMpegSplitterFilter*)m_pSplitter)->IsHdmvDvbSubPinDrying())) {
		m_queue.Add(p);
		return m_hrDeliver;
	}

	return __super::QueuePacket(std::move(p));
}

STDMETHODIMP CMpegSplitterOutputPin::Connect(IPin* pReceivePin, const AM_MEDIA_TYPE* pmt)
{
	HRESULT		hr;
	PIN_INFO	PinInfo;

	if (SUCCEEDED(pReceivePin->QueryPinInfo(&PinInfo))) {
		GUID FilterClsid;
		if (SUCCEEDED(PinInfo.pFilter->GetClassID(&FilterClsid))) {
			if (FilterClsid == CLSID_DMOWrapperFilter) {
				(static_cast<CMpegSplitterFilter*>(m_pFilter))->SetPipo(true);
			}
		}
		PinInfo.pFilter->Release();
	}

	hr = __super::Connect(pReceivePin, pmt);

	if (S_OK == hr && m_mt.majortype == MEDIATYPE_Subtitle) {
		if (m_mt.subtype == MEDIASUBTYPE_HDMVSUB) {
			m_SubtitleType = hdmvsub;
			(static_cast<CMpegSplitterFilter*>(m_pFilter))->m_hasHdmvDvbSubPin = true;
		}
		else if (m_mt.subtype == MEDIASUBTYPE_DVB_SUBTITLES) {
			m_SubtitleType = dvbsub;
			(static_cast<CMpegSplitterFilter*>(m_pFilter))->m_hasHdmvDvbSubPin = true;
		}
		else {
			m_SubtitleType = not_hdmv_dvbsub;
			(static_cast<CMpegSplitterFilter*>(m_pFilter))->m_hasHdmvDvbSubPin = false; // only one output pin for subtitles
		}
	}

	(static_cast<CMpegSplitterFilter*>(m_pFilter))->SetPipo(false);

	return hr;
}
