/******************************************************************************
MIT License

Copyright(c) 2025 René Pagel

Filename: DSAbfrage.cpp
For more information see https://github.com/RePag-net/ProtocolServer

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files(the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and /or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions :

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
******************************************************************************/
#include "HProtocolServer.h"
#include "OBasisServer.h"
#include "TProtokollServer.h"
#include "DatenBank.h"
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::FeldWert(_In_ BYTE ucTabelle, _In_ void* pvDatenSatz, _In_ BYTE ucSpalte, _In_ COProtokollServer* pRePagServer)
{
  BYTE ucBytes; ULONG ulBytes; USHORT usBytes;
  TTLErhohen(ucTabelle, pvDatenSatz, ucSpalte);
  switch(FeldTyp(vstTabellen[ucTabelle].vucStatusSpalten[ucSpalte])){
    case FT_SHORTSTR:
			ucBytes = (BYTE)_Datenfeld.ulLange; pRePagServer->Schreibe(&ucBytes, BY_BYTE);
      if(!_Datenfeld.vbWert) pRePagServer->Schreibe(LeseFeld(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer->ucInfo), _Datenfeld.ulLange);
      else pRePagServer->Schreibe(_Datenfeld.vbWert, _Datenfeld.ulLange);
      break;
    case FT_MEMOSTR:
			usBytes = (USHORT)_Datenfeld.ulLange; pRePagServer->Schreibe(&usBytes, BY_USHORT);
      if(!_Datenfeld.vbWert) pRePagServer->Schreibe(LeseFeld(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer->ucInfo), _Datenfeld.ulLange);
      else pRePagServer->Schreibe(_Datenfeld.vbWert, _Datenfeld.ulLange);
      break;
    case FT_SMALLIMAGE: 
			if(!_Datenfeld.vbWert) LeseFeldDatei(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer->ucInfo);
      if(_Datenfeld.vbWert){
        usBytes = *(PUSHORT)_Datenfeld.vbWert + *(PBYTE)&_Datenfeld.vbWert[2] + 1;
        pRePagServer->Schreibe(&usBytes, BY_USHORT);
        pRePagServer->Schreibe(&_Datenfeld.vbWert[2], BY_BYTE);
        pRePagServer->Schreibe(&_Datenfeld.vbWert[_Datenfeld.ulLange - *(PBYTE)&_Datenfeld.vbWert[2]], *(PBYTE)&_Datenfeld.vbWert[2]);
        pRePagServer->Schreibe(&_Datenfeld.vbWert[_Datenfeld.ulLange], *(PUSHORT)_Datenfeld.vbWert);
      }
      else{ usBytes = (USHORT)_Datenfeld.ulLange; pRePagServer->Schreibe(&usBytes, BY_USHORT); }
      break;
    case FT_VIDEO:
    case FT_AUDIO:
    case FT_DOCUMENT:
    case FT_BIGIMAGE:
		case FT_LONGSTR:
			if(!_Datenfeld.vbWert) LeseFeldDatei(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer->ucInfo);
      if(_Datenfeld.vbWert){
        ulBytes = *(PULONG)_Datenfeld.vbWert + *(PBYTE)&_Datenfeld.vbWert[4] + 1;
        pRePagServer->Schreibe(&ulBytes, BY_ULONG);
        pRePagServer->Schreibe(&_Datenfeld.vbWert[4], BY_BYTE);
        pRePagServer->Schreibe(&_Datenfeld.vbWert[_Datenfeld.ulLange - *(PBYTE)&_Datenfeld.vbWert[4]], *(PBYTE)&_Datenfeld.vbWert[4]);
        pRePagServer->Schreibe(&_Datenfeld.vbWert[_Datenfeld.ulLange], *(PULONG)_Datenfeld.vbWert);
        VMFreiS(vmDBFelder, _Datenfeld.vbWert); _Datenfeld.vbWert = nullptr;
      }
      else pRePagServer->Schreibe(&_Datenfeld.ulLange, BY_ULONG);
      break;
    default:
			if(!_Datenfeld.vbWert) pRePagServer->Schreibe(LeseFeld(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer->ucInfo), _Datenfeld.ulLange);
      else pRePagServer->Schreibe(_Datenfeld.vbWert, _Datenfeld.ulLange);
  }
  LeaveCriticalSection(&_Datensatz->csDatensatz);
  if(pRePagServer->ucInfo) FehlerEintrag(pBasisServer->asName, "DBEngine_FeldWert_1", pRePagServer->ucInfo);
}
//------------------------------------------------------------------------------------------------------------------------------------------
void* __vectorcall COBasisServer::FeldWert(_In_ BYTE ucTabelle, _In_ void* pvDatenSatz, _In_ BYTE ucSpalte,
																				   _Out_ void* pvFeldWert, _Out_ BYTE& ucInfo)
{
  TTLErhohen(ucTabelle, pvDatenSatz, ucSpalte);
  if(!_Datenfeld.vbWert){
    MemCopy(pvFeldWert, LeseFeld(ucTabelle, pvDatenSatz, ucSpalte, ucInfo), _Datenfeld.ulLange);
    if(ucInfo){ FehlerEintrag(pBasisServer->asName, "DBEngine_FeldWert_2", ucInfo); pvFeldWert = nullptr; }
  }
	else{	MemCopy(pvFeldWert, _Datenfeld.vbWert, _Datenfeld.ulLange); ucInfo = DB_KEINFEHLER; }
  LeaveCriticalSection(&_Datensatz->csDatensatz);
  return pvFeldWert;
}
//------------------------------------------------------------------------------------------------------------------------------------------
COStringA* __vectorcall COBasisServer::FeldWertString(_In_ BYTE ucTabelle, _In_ void* pvDatenSatz, _In_ BYTE ucSpalte,
																									    _Out_ COStringA* pasFeldWert, _Out_ BYTE& ucInfo)
{
  TTLErhohen(ucTabelle, pvDatenSatz, ucSpalte);
  if(_Datenfeld.ulLange){
    pasFeldWert->SetLength(_Datenfeld.ulLange);
    if(!_Datenfeld.vbWert){
      MemCopy(pasFeldWert->c_Str(), LeseFeld(ucTabelle, pvDatenSatz, ucSpalte, ucInfo), _Datenfeld.ulLange);
      if(ucInfo){ FehlerEintrag(pBasisServer->asName, "DBEngine_FeldWertString", ucInfo); pasFeldWert = nullptr; }
    }
		else{ MemCopy(pasFeldWert->c_Str(), _Datenfeld.vbWert, _Datenfeld.ulLange); ucInfo = DB_KEINFEHLER; }
  }
  LeaveCriticalSection(&_Datensatz->csDatensatz);
  return pasFeldWert;
}
//------------------------------------------------------------------------------------------------------------------------------------------
COComma4* __vectorcall COBasisServer::FeldWertKomma4(_In_ BYTE ucTabelle, _In_ void* pvDatenSatz, _In_ BYTE ucSpalte,
																									   _Out_ COComma4* pk4FeldWert, _Out_ BYTE& ucInfo)
{ 
  TTLErhohen(ucTabelle, pvDatenSatz, ucSpalte);
  if(!_Datenfeld.vbWert) pk4FeldWert->Write(LeseFeld(ucTabelle, pvDatenSatz, ucSpalte, ucInfo));
	else{ pk4FeldWert->Write(_Datenfeld.vbWert); ucInfo = DB_KEINFEHLER; }
  LeaveCriticalSection(&_Datensatz->csDatensatz);
	if(ucInfo){ FehlerEintrag(pBasisServer->asName, "DBEngine_FeldWertKomma4", ucInfo); pk4FeldWert = nullptr; }
  return pk4FeldWert;
}
//------------------------------------------------------------------------------------------------------------------------------------------
COComma4_80* __vectorcall COBasisServer::FeldWertKomma4_80(_In_ BYTE ucTabelle, _In_ void* pvDatenSatz, _In_ BYTE ucSpalte,
																												   _Out_ COComma4_80* pk4gFeldWert, _Out_ BYTE& ucInfo)
{
  TTLErhohen(ucTabelle, pvDatenSatz, ucSpalte);
  if(!_Datenfeld.vbWert)	pk4gFeldWert->Write(LeseFeld(ucTabelle, pvDatenSatz, ucSpalte, ucInfo));
	else{ pk4gFeldWert->Write(_Datenfeld.vbWert); ucInfo = DB_KEINFEHLER; }
  LeaveCriticalSection(&_Datensatz->csDatensatz);
  if(ucInfo){ FehlerEintrag(pBasisServer->asName, "DBEngine_FeldWertKomma4_80", ucInfo); pk4gFeldWert = nullptr; }
  return pk4gFeldWert;
}
//------------------------------------------------------------------------------------------------------------------------------------------
COTime* __vectorcall COBasisServer::FeldWertZeit(_In_ BYTE ucTabelle, _In_ void* pvDatenSatz, _In_ BYTE ucSpalte,
																							   _Out_ COTime* pzFeldWert, _Out_ BYTE& ucInfo)
{
  TTLErhohen(ucTabelle, pvDatenSatz, ucSpalte);
  if(!_Datenfeld.vbWert) pzFeldWert->Write(LeseFeld(ucTabelle, pvDatenSatz, ucSpalte, ucInfo));
	else{ pzFeldWert->Write(_Datenfeld.vbWert); ucInfo = DB_KEINFEHLER; }
  LeaveCriticalSection(&_Datensatz->csDatensatz);
	if(ucInfo){ FehlerEintrag(pBasisServer->asName, "DBEngine_FeldWertZeit", ucInfo); pzFeldWert = nullptr; }
  return pzFeldWert;
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::FeldWertS(_In_ BYTE ucTabelle, _In_ void* pvDatenSatz, _In_ BYTE ucSpalte, _In_ COProtokollServer* pRePagServer)
{
  BYTE ucBytes; ULONG ulBytes; USHORT usBytes;
  TTLErhohen(ucTabelle, pvDatenSatz, ucSpalte);
  switch(FeldTyp(vstTabellen[ucTabelle].vucStatusSpalten[ucSpalte])){
    case FT_SHORTSTR:
			ucBytes = (BYTE)_Datenfeld.ulLange; pRePagServer->Schreibe(&ucBytes, BY_BYTE);
      if(!_Datenfeld.vbWert) pRePagServer->Schreibe(LeseFeldS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer->ucInfo), _Datenfeld.ulLange);
      else pRePagServer->Schreibe(_Datenfeld.vbWert, _Datenfeld.ulLange);
      break;
    case FT_MEMOSTR:
			usBytes = (USHORT)_Datenfeld.ulLange; pRePagServer->Schreibe(&usBytes, BY_USHORT);
      if(!_Datenfeld.vbWert) pRePagServer->Schreibe(LeseFeldS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer->ucInfo), _Datenfeld.ulLange);
      else pRePagServer->Schreibe(_Datenfeld.vbWert, _Datenfeld.ulLange);
      break;
    case FT_SMALLIMAGE: 
			if(!_Datenfeld.vbWert) LeseFeldDateiS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer->ucInfo);
      if(_Datenfeld.vbWert){
        usBytes = (USHORT)*(PUSHORT)_Datenfeld.vbWert + *(PBYTE)&_Datenfeld.vbWert[2] + 1;
        pRePagServer->Schreibe(&usBytes, BY_USHORT);
        pRePagServer->Schreibe(&_Datenfeld.vbWert[2], BY_BYTE);
        pRePagServer->Schreibe(&_Datenfeld.vbWert[_Datenfeld.ulLange - *(PBYTE)&_Datenfeld.vbWert[2]], *(PBYTE)&_Datenfeld.vbWert[2]);
        pRePagServer->Schreibe(&_Datenfeld.vbWert[_Datenfeld.ulLange], *(PUSHORT)_Datenfeld.vbWert);
      }
      else{ usBytes = (USHORT)_Datenfeld.ulLange; pRePagServer->Schreibe(&usBytes, BY_USHORT); }
      break;
    case FT_VIDEO:
    case FT_AUDIO:
    case FT_DOCUMENT:
    case FT_BIGIMAGE:
    case FT_LONGSTR:
			if(!_Datenfeld.vbWert) LeseFeldDateiS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer->ucInfo);
      if(_Datenfeld.vbWert){
        ulBytes = *(PULONG)_Datenfeld.vbWert + *(PBYTE)&_Datenfeld.vbWert[4] + 1;
        pRePagServer->Schreibe(&ulBytes, BY_ULONG);
        pRePagServer->Schreibe(&_Datenfeld.vbWert[4], BY_BYTE);
        pRePagServer->Schreibe(&_Datenfeld.vbWert[_Datenfeld.ulLange - *(PBYTE)&_Datenfeld.vbWert[4]], *(PBYTE)&_Datenfeld.vbWert[4]);
        pRePagServer->Schreibe(&_Datenfeld.vbWert[_Datenfeld.ulLange], *(PULONG)_Datenfeld.vbWert);
        VMFreiS(vmDBFelder, _Datenfeld.vbWert); _Datenfeld.vbWert = NULL;
      }
      else pRePagServer->Schreibe(&_Datenfeld.ulLange, BY_ULONG);
      break;
    default:
			if(!_Datenfeld.vbWert) pRePagServer->Schreibe(LeseFeldS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer->ucInfo), _Datenfeld.ulLange);
      else pRePagServer->Schreibe(_Datenfeld.vbWert, _Datenfeld.ulLange);
  }
  LeaveCriticalSection(&_Datensatz->csDatensatz);
	if(pRePagServer->ucInfo) FehlerEintrag(pBasisServer->asName, "DBEngine_FeldWertS", pRePagServer->ucInfo);
}
//------------------------------------------------------------------------------------------------------------------------------------------
void* __vectorcall COBasisServer::FeldWertS(_In_ BYTE ucTabelle, _In_ void* pvDatenSatz, _In_ BYTE ucSpalte,
																						_Out_ void* pvFeldWert, _Out_ BYTE& ucInfo)
{
  TTLErhohen(ucTabelle, pvDatenSatz, ucSpalte);
  if(!_Datenfeld.vbWert) MemCopy(pvFeldWert, LeseFeldS(ucTabelle, pvDatenSatz, ucSpalte, ucInfo), _Datenfeld.ulLange);
	else{ MemCopy(pvFeldWert, _Datenfeld.vbWert, _Datenfeld.ulLange); ucInfo = DB_KEINFEHLER; }
  LeaveCriticalSection(&_Datensatz->csDatensatz);
  if(ucInfo){ FehlerEintrag(pBasisServer->asName, "DBEngine_FeldWertS_2", ucInfo); pvFeldWert = nullptr; }
  return pvFeldWert;
}
//------------------------------------------------------------------------------------------------------------------------------------------
COStringA* __vectorcall COBasisServer::FeldWertStringS(_In_ BYTE ucTabelle, _In_ void* pvDatenSatz, _In_ BYTE ucSpalte,
																											 _Out_ COStringA* pasFeldWert, _Out_ BYTE& ucInfo)
{
  TTLErhohen(ucTabelle, pvDatenSatz, ucSpalte);
  pasFeldWert->SetLength(_Datenfeld.ulLange);
  if(_Datenfeld.ulLange){
    if(!_Datenfeld.vbWert)	MemCopy(pasFeldWert->c_Str(), LeseFeldS(ucTabelle, pvDatenSatz, ucSpalte, ucInfo), _Datenfeld.ulLange);
		else{ MemCopy(pasFeldWert->c_Str(), _Datenfeld.vbWert, _Datenfeld.ulLange); ucInfo = DB_KEINFEHLER; }
  }
  LeaveCriticalSection(&_Datensatz->csDatensatz);
  if(ucInfo){ FehlerEintrag(pBasisServer->asName, "DBEngine_FeldWertStringS", ucInfo); pasFeldWert = nullptr; }
  return pasFeldWert;
}
//------------------------------------------------------------------------------------------------------------------------------------------
COComma4* __vectorcall COBasisServer::FeldWertKomma4S(_In_ BYTE ucTabelle, _In_ void* pvDatenSatz, _In_ BYTE ucSpalte,
																											_Out_ COComma4* pk4FeldWert, _Out_ BYTE& ucInfo)
{
  TTLErhohen(ucTabelle, pvDatenSatz, ucSpalte);
  if(!_Datenfeld.vbWert)	pk4FeldWert->Write(LeseFeldS(ucTabelle, pvDatenSatz, ucSpalte, ucInfo));
	else{ pk4FeldWert->Write(_Datenfeld.vbWert); ucInfo = DB_KEINFEHLER; }
  LeaveCriticalSection(&_Datensatz->csDatensatz);
	if(ucInfo){ FehlerEintrag(pBasisServer->asName, "DBEngine_FeldWertKomma4S", ucInfo); pk4FeldWert = nullptr; }
  return pk4FeldWert;
}
//------------------------------------------------------------------------------------------------------------------------------------------
COComma4_80* __vectorcall COBasisServer::FeldWertKomma4_80S(_In_ BYTE ucTabelle, _In_ void* pvDatenSatz, _In_ BYTE ucSpalte,
																														_Out_ COComma4_80* pk4gFeldWert, _Out_ BYTE& ucInfo)
{
  TTLErhohen(ucTabelle, pvDatenSatz, ucSpalte);
  if(!_Datenfeld.vbWert)	pk4gFeldWert->Write(LeseFeldS(ucTabelle, pvDatenSatz, ucSpalte, ucInfo));
	else{ pk4gFeldWert->Write(_Datenfeld.vbWert); ucInfo = DB_KEINFEHLER; }
  LeaveCriticalSection(&_Datensatz->csDatensatz);
  if(ucInfo){ FehlerEintrag(pBasisServer->asName, "DBEngine_FeldWertKomma4_80S", ucInfo); pk4gFeldWert = nullptr; }
  return pk4gFeldWert;
}
//------------------------------------------------------------------------------------------------------------------------------------------
COTime* __vectorcall COBasisServer::FeldWertZeitS(_In_ BYTE ucTabelle, _In_ void* pvDatenSatz, _In_ BYTE ucSpalte,
																									_Out_ COTime* pzFeldWert, _Out_ BYTE& ucInfo)
{
  TTLErhohen(ucTabelle, pvDatenSatz, ucSpalte);
  if(!_Datenfeld.vbWert)	pzFeldWert->Write(LeseFeldS(ucTabelle, pvDatenSatz, ucSpalte, ucInfo));
	else{ pzFeldWert->Write(_Datenfeld.vbWert); ucInfo = DB_KEINFEHLER; }
  LeaveCriticalSection(&_Datensatz->csDatensatz);
  if(ucInfo){ FehlerEintrag(pBasisServer->asName, "DBEngine_FeldWertZeitS", ucInfo); pzFeldWert = nullptr; }
  return pzFeldWert;
}
//------------------------------------------------------------------------------------------------------------------------------------------
BYTE __vectorcall COBasisServer::DSAlteFeldWerte(_Inout_ STDSAndern& stDSAndern, _Inout_ BYTE& ucInfo)
{
  for(BYTE ucSpalte = 0; ucSpalte < vstTabellen[stDSAndern.ucTabelle].ucSpalten; ucSpalte++){
    switch(FeldTyp(vstTabellen[stDSAndern.ucTabelle].vucStatusSpalten[ucSpalte])){
      case FT_SHORTSTR:
				stDSAndern.vpstFelderAlt[ucSpalte].ulLange = _Datenfeld_Andern.ulLange;
        stDSAndern.vpstFelderAlt[ucSpalte].vbWert = VMBlock(stDSAndern.vpstFelderAlt[ucSpalte].ulLange);
        if(!_Datenfeld_Andern.vbWert)
          MemCopy(stDSAndern.vpstFelderAlt[ucSpalte].vbWert, LeseFeld(stDSAndern.ucTabelle, stDSAndern.pvDatenSatz, ucSpalte, ucInfo),
                  stDSAndern.vpstFelderAlt[ucSpalte].ulLange);
        else MemCopy(stDSAndern.vpstFelderAlt[ucSpalte].vbWert, _Datenfeld_Andern.vbWert, stDSAndern.vpstFelderAlt[ucSpalte].ulLange);
        stDSAndern.ulBytesAlt += stDSAndern.vpstFelderAlt[ucSpalte].ulLange + 1; break;
      case FT_VIDEO:
      case FT_AUDIO:
      case FT_DOCUMENT:
      case FT_BIGIMAGE:
      case FT_MEMOSTR:
      case FT_LISTSTR:
      case FT_LONGSTR:
      case FT_SMALLIMAGE: break;
      default:
				if(!_Datenfeld_Andern.vbWert)
          MemCopy(stDSAndern.vpstFelderAlt[ucSpalte].vbWert, LeseFeld(stDSAndern.ucTabelle, stDSAndern.pvDatenSatz, ucSpalte, ucInfo),
                  stDSAndern.vpstFelderAlt[ucSpalte].ulLange);
        else MemCopy(stDSAndern.vpstFelderAlt[ucSpalte].vbWert, _Datenfeld_Andern.vbWert, stDSAndern.vpstFelderAlt[ucSpalte].ulLange);
        stDSAndern.ulBytesAlt += stDSAndern.vpstFelderAlt[ucSpalte].ulLange;
    }
    if(_Datensatz_Andern->vstDBFelder[ucSpalte].ucTTL + 1 <= 0xFF) _Datensatz_Andern->vstDBFelder[ucSpalte].ucTTL++;
  }
  if(ucInfo) FehlerEintrag(pBasisServer->asName, "DBEngine_DSAlteFeldWerteAndern", ucInfo);
  return ucInfo;
}
//------------------------------------------------------------------------------------------------------------------------------------------
BYTE __vectorcall COBasisServer::DSAlteFeldWerte(_Inout_ STDSLoschen& stDSLoschen, _Inout_ BYTE& ucInfo)
{
  for(BYTE ucSpalte = 0; ucSpalte < vstTabellen[stDSLoschen.ucTabelle].ucSpalten; ucSpalte++){
    switch(FeldTyp(vstTabellen[stDSLoschen.ucTabelle].vucStatusSpalten[ucSpalte])){
      case FT_SHORTSTR:
				stDSLoschen.vpstFelder[ucSpalte].ulLange = _Datenfeld_Loschen.ulLange;
        stDSLoschen.vpstFelder[ucSpalte].vbWert = VMBlock(stDSLoschen.vpstFelder[ucSpalte].ulLange);
        if(!_Datenfeld_Loschen.vbWert)
          MemCopy(stDSLoschen.vpstFelder[ucSpalte].vbWert, LeseFeld(stDSLoschen.ucTabelle, stDSLoschen.pvDatenSatz, ucSpalte, ucInfo),
                  stDSLoschen.vpstFelder[ucSpalte].ulLange);
        else MemCopy(stDSLoschen.vpstFelder[ucSpalte].vbWert, _Datenfeld_Loschen.vbWert, stDSLoschen.vpstFelder[ucSpalte].ulLange);
        stDSLoschen.ulBytes += stDSLoschen.vpstFelder[ucSpalte].ulLange + 1;
				break;
      case FT_VIDEO:
      case FT_AUDIO:
      case FT_DOCUMENT:
      case FT_BIGIMAGE:
      case FT_MEMOSTR:
      case FT_LISTSTR:
      case FT_LONGSTR:
      case FT_SMALLIMAGE: break;
      default:
				if(!_Datenfeld_Loschen.vbWert)
          MemCopy(stDSLoschen.vpstFelder[ucSpalte].vbWert, LeseFeld(stDSLoschen.ucTabelle, stDSLoschen.pvDatenSatz, ucSpalte, ucInfo),
                  stDSLoschen.vpstFelder[ucSpalte].ulLange);
        else MemCopy(stDSLoschen.vpstFelder[ucSpalte].vbWert, _Datenfeld_Loschen.vbWert, stDSLoschen.vpstFelder[ucSpalte].ulLange);
        stDSLoschen.ulBytes += stDSLoschen.vpstFelder[ucSpalte].ulLange;
    }
    if(_Datensatz_Loschen->vstDBFelder[ucSpalte].ucTTL + 1 <= 0xFF) _Datensatz_Loschen->vstDBFelder[ucSpalte].ucTTL++;
  }
  if(ucInfo) FehlerEintrag(pBasisServer->asName, "DBEngine_DSAlteFeldWerteLoschen", ucInfo);
  return ucInfo;
}
//------------------------------------------------------------------------------------------------------------------------------------------
unsigned char __vectorcall COBasisServer::Parsen(unsigned char& ucEnthalten, unsigned char& ucWurzel, unsigned char ucTabelle, unsigned char ucSuchSpalte,
                                              COStringA* vasDBParam, COProtokollServer* pRePagServer)
{
  BYTE ucSpalte; ucEnthalten = 0; ucWurzel = 0;
  if(!vasDBParam->Length()) pRePagServer->ucInfo = DB_KEINSUCHPARAM;
  else{
    if((*vasDBParam)[0] == 0x25){ vasDBParam->ShortLeft(1); ucEnthalten = 1; }
    if(vasDBParam->Length() && (*vasDBParam)[vasDBParam->Length() - 1] == 0x25){ vasDBParam->ShortRightOne(); ucEnthalten += 2; }
    if(vasDBParam->Length() && (*vasDBParam)[0] == 0x3e){ vasDBParam->ShortLeft(1); ucEnthalten = 7; }
    if(vasDBParam->Length() && (*vasDBParam)[vasDBParam->Length() - 1] == 0x3c){ vasDBParam->ShortRightOne(); ucEnthalten += 2; }
    if(vasDBParam->Length() && (*vasDBParam)[0] == 0x3c){ vasDBParam->ShortLeft(1); ucEnthalten = 8; }

    if(!vasDBParam->Length()) ucEnthalten = 4;

    if(!ucEnthalten && vstTabellen[ucTabelle].vucStatusSpalten[ucSuchSpalte] & FT_KEY){
      ucEnthalten = 5;
      for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucLetztesSortierFeld; ucSpalte++){
        if(ucSpalte == ucSuchSpalte) break;
        if(vstTabellen[ucTabelle].vucStatusSpalten[ucSpalte] & FT_KEY) ucWurzel++;
      }
      if(!ucSuchSpalte) ucEnthalten++;
    }
  }
  return pRePagServer->ucInfo;
}
//------------------------------------------------------------------------------------------------------------------------------------------
unsigned char __vectorcall COBasisServer::TabSuchen(unsigned char ucTabelle, unsigned char ucSuchSpalte, COStringA* vasDBParam, COProtokollServer* pRePagServer)
{
  BYTE ucEnthalten = 0, ucSpalte, ucWurzel = 0;
  if(Parsen(ucEnthalten, ucWurzel, ucTabelle, ucSuchSpalte, vasDBParam, pRePagServer)) return pRePagServer->ucInfo;

  char cSuch, cSuchParam, cSuchParam_1; BYTE ucSuch, ucSuchParam, ucSuchParam_1, ucPosition; short sSuch, sSuchParam, sSuchParam_1;
  USHORT usSuch, usSuchParam, usSuchParam_1; float fSuch, fSuchParam, fSuchParam_1; long lSuch, lSuchParam, lSuchParam_1; ULONG ulSuch, ulSuchParam, ulSuchParam_1;
  long long llSuch, llSuchParam, llSuchParam_1; double dSuch, dSuchParam, dSuchParam_1; char c21Zahl[21];
  COComma4* vk4Such = COComma4V(); COComma4* vk4SuchVon = COComma4V(); COComma4* vk4SuchBis = COComma4V();
  COComma4_80* vk4gSuch = COComma4_80V(); COComma4_80* vk4gSuchVon = COComma4_80V(); COComma4_80* vk4gSuchBis = COComma4_80V();
  COTime* vzSuch = COTimeV(); COTime* vzSuchVon = COTimeV(); COTime* vzSuchBis = COTimeV(); COStringA* vasSuch = COStringAV();

  void* pvDatenSatz;
  switch(ucEnthalten){
    case 0:
			switch(FeldTyp(vstTabellen[ucTabelle].vucStatusSpalten[ucSuchSpalte])){
				case FT_SHORTSTR:
					pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						if(*FeldWertStringS(ucTabelle, pvDatenSatz, ucSuchSpalte, vasSuch, pRePagServer->ucInfo) == *vasDBParam)
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle);	break;
				case FT_BYTE:
				case FT_BOOL:
					vasDBParam->BYTE(ucSuchParam); pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						if(*(PBYTE)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &ucSuch, pRePagServer->ucInfo) == ucSuchParam)
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle);	break;
				case FT_CHAR: 
					vasDBParam->CHAR(cSuchParam); pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						if(*(PCHAR)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &cSuch, pRePagServer->ucInfo) == cSuchParam)
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle);	break;
				case FT_SHORT:
					vasDBParam->SHORT(sSuchParam); pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						if(*(PSHORT)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &sSuch, pRePagServer->ucInfo) == sSuchParam)
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle);	break;
				case FT_USHORT:
					vasDBParam->USHORT(usSuchParam); pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						if(*(PUSHORT)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &usSuch, pRePagServer->ucInfo) == usSuchParam)
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle); break;
				case FT_LONG:
					vasDBParam->LONG(lSuchParam); pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						if(*(PLONG)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &lSuch, pRePagServer->ucInfo) == lSuchParam)
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle); break;
				case FT_ULONG:
					vasDBParam->ULONG(ulSuchParam); pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						if(*(PULONG)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &ulSuch, pRePagServer->ucInfo) == ulSuchParam)
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle); break;
				case FT_LONGLONG:
					vasDBParam->LONGLONG(llSuchParam); pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						if(*(PLONGLONG)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &llSuch, pRePagServer->ucInfo) == llSuchParam)
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle); break;
				case FT_FLOAT:
					vasDBParam->FLOAT(fSuchParam); pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						if(*(float*)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &fSuch, pRePagServer->ucInfo) == fSuchParam)
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle);	break;
				case FT_DOUBLE:
					vasDBParam->DOUBLE(dSuchParam); pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						if(*(double*)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &dSuch, pRePagServer->ucInfo) == dSuchParam)
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle); break;
				case FT_COMMA4:
					vasDBParam->COMMA4(vk4SuchVon); pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						if(*(COComma4*)FeldWertKomma4S(ucTabelle, pvDatenSatz, ucSuchSpalte, vk4Such, pRePagServer->ucInfo) == *vk4SuchVon)
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle);	break;
				case FT_COMMA4_80:
					vasDBParam->COMMA4_80(vk4gSuchVon); pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						if(*(COComma4_80*)FeldWertKomma4_80S(ucTabelle, pvDatenSatz, ucSuchSpalte, vk4gSuch, pRePagServer->ucInfo) == *vk4gSuchVon)
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle);	break;
				case FT_DATE:
				case FT_TIME:
					*vzSuchVon = vasDBParam->SubString(vasSuch, 1, vasDBParam->Length())->c_Str(); pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						if(*(COTime*)FeldWertZeitS(ucTabelle, pvDatenSatz, ucSuchSpalte, vzSuch, pRePagServer->ucInfo) == *vzSuchVon)
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle);	break;
      } break;
    case 1:
			switch(FeldTyp(vstTabellen[ucTabelle].vucStatusSpalten[ucSuchSpalte])){
				case FT_SHORTSTR:
					pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						FeldWertStringS(ucTabelle, pvDatenSatz, ucSuchSpalte, vasSuch, pRePagServer->ucInfo);
						if(StrContainRight(vasSuch->c_Str(), vasSuch->Length(), vasDBParam->c_Str(), vasDBParam->Length()))
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle);	break;
				case FT_BYTE:
				case FT_BOOL:
					pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						*vasSuch = ULONGtoCHAR(c21Zahl, *(PBYTE)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &ucSuch, pRePagServer->ucInfo));
						if(StrContainRight(vasSuch->c_Str(), vasSuch->Length(), vasDBParam->c_Str(), vasDBParam->Length()))
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle);	break;
				case FT_CHAR:
					pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						*vasSuch = LONGtoCHAR(c21Zahl, *(PCHAR)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &cSuch, pRePagServer->ucInfo));
						if(StrContainRight(vasSuch->c_Str(), vasSuch->Length(), vasDBParam->c_Str(), vasDBParam->Length()))
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle);	break;
				case FT_SHORT:
					pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						*vasSuch = LONGtoCHAR(c21Zahl, *(PSHORT)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &sSuch, pRePagServer->ucInfo));
						if(StrContainRight(vasSuch->c_Str(), vasSuch->Length(), vasDBParam->c_Str(), vasDBParam->Length()))
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle);	break;
				case FT_USHORT:
					pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						*vasSuch = ULONGtoCHAR(c21Zahl, *(PUSHORT)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &usSuch, pRePagServer->ucInfo));
						if(StrContainRight(vasSuch->c_Str(), vasSuch->Length(), vasDBParam->c_Str(), vasDBParam->Length()))
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle);	break;
				case FT_LONG:
					pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						*vasSuch = LONGtoCHAR(c21Zahl, *(PLONG)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &lSuch, pRePagServer->ucInfo));
						if(StrContainRight(vasSuch->c_Str(), vasSuch->Length(), vasDBParam->c_Str(), vasDBParam->Length()))
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle); break;
				case FT_ULONG:
					pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						*vasSuch = ULONGtoCHAR(c21Zahl, *(PULONG)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &ulSuch, pRePagServer->ucInfo));
						if(StrContainRight(vasSuch->c_Str(), vasSuch->Length(), vasDBParam->c_Str(), vasDBParam->Length()))
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle); break;
				case FT_LONGLONG:
					pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						*vasSuch = LONGLONGtoCHAR(c21Zahl, *(PLONGLONG)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &llSuch, pRePagServer->ucInfo));
						if(StrContainRight(vasSuch->c_Str(), vasSuch->Length(), vasDBParam->c_Str(), vasDBParam->Length()))
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle); break;
				case FT_FLOAT:
					pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						*vk4Such = *(float*)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &fSuch, pRePagServer->ucInfo);
						Comma4toStringA(vasSuch, vk4Such, 4);
						if(StrContainRight(vasSuch->c_Str(), vasSuch->Length(), vasDBParam->c_Str(), vasDBParam->Length()))
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle);	break;
				case FT_DOUBLE:
					pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						*vk4Such = *(double*)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &dSuch, pRePagServer->ucInfo);
						Comma4toStringA(vasSuch, vk4Such, 4);
						if(StrContainRight(vasSuch->c_Str(), vasSuch->Length(), vasDBParam->c_Str(), vasDBParam->Length()))
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle); break;
				case FT_COMMA4:
					pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						Comma4toStringA(vasSuch, (COComma4*)FeldWertKomma4S(ucTabelle, pvDatenSatz, ucSuchSpalte, vk4Such, pRePagServer->ucInfo), 4);
						if(StrContainRight(vasSuch->c_Str(), vasSuch->Length(), vasDBParam->c_Str(), vasDBParam->Length()))
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle);	break;
				case FT_COMMA4_80:
					pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						Comma4_80toStringA(vasSuch, (COComma4_80*)FeldWertKomma4_80S(ucTabelle, pvDatenSatz, ucSuchSpalte, vk4gSuch, pRePagServer->ucInfo), 4);
						if(StrContainRight(vasSuch->c_Str(), vasSuch->Length(), vasDBParam->c_Str(), vasDBParam->Length()))
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle);	break;
				case FT_DATE:
				case FT_TIME:
					pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						FeldWertZeitS(ucTabelle, pvDatenSatz, ucSuchSpalte, vzSuch, pRePagServer->ucInfo)->StrDateTime(vasSuch);
						if(StrContainRight(vasSuch->c_Str(), vasSuch->Length(), vasDBParam->c_Str(), vasDBParam->Length()))
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle);	break;
			} break;
    case 2:
			switch(FeldTyp(vstTabellen[ucTabelle].vucStatusSpalten[ucSuchSpalte])){
				case FT_SHORTSTR:
					pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						FeldWertStringS(ucTabelle, pvDatenSatz, ucSuchSpalte, vasSuch, pRePagServer->ucInfo);
						if(StrContainLeft(vasSuch->c_Str(), vasSuch->Length(), vasDBParam->c_Str(), vasDBParam->Length()))
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle);	break;
				case FT_BYTE:
				case FT_BOOL:
					pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						*vasSuch = ULONGtoCHAR(c21Zahl, *(PBYTE)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &ucSuch, pRePagServer->ucInfo));
						if(StrContainLeft(vasSuch->c_Str(), vasSuch->Length(), vasDBParam->c_Str(), vasDBParam->Length()))
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle);	break;
				case FT_CHAR:
					pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						*vasSuch = LONGtoCHAR(c21Zahl, *(PCHAR)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &cSuch, pRePagServer->ucInfo));
						if(StrContainLeft(vasSuch->c_Str(), vasSuch->Length(), vasDBParam->c_Str(), vasDBParam->Length()))
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle);	break;
				case FT_SHORT:
					pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						*vasSuch = LONGtoCHAR(c21Zahl, *(PSHORT)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &sSuch, pRePagServer->ucInfo));
						if(StrContainLeft(vasSuch->c_Str(), vasSuch->Length(), vasDBParam->c_Str(), vasDBParam->Length()))
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle); break;
				case FT_USHORT:
					pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						*vasSuch = ULONGtoCHAR(c21Zahl, *(PUSHORT)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &usSuch, pRePagServer->ucInfo));
						if(StrContainLeft(vasSuch->c_Str(), vasSuch->Length(), vasDBParam->c_Str(), vasDBParam->Length()))
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle);	break;
				case FT_LONG:
					pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						*vasSuch = LONGtoCHAR(c21Zahl, *(PLONG)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &lSuch, pRePagServer->ucInfo));
						if(StrContainLeft(vasSuch->c_Str(), vasSuch->Length(), vasDBParam->c_Str(), vasDBParam->Length()))
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle); break;
				case FT_ULONG:
					pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						*vasSuch = ULONGtoCHAR(c21Zahl, *(PULONG)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &ulSuch, pRePagServer->ucInfo));
						if(StrContainLeft(vasSuch->c_Str(), vasSuch->Length(), vasDBParam->c_Str(), vasDBParam->Length()))
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle); break;
				case FT_LONGLONG:
					pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						*vasSuch = LONGLONGtoCHAR(c21Zahl, *(PLONGLONG)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &llSuch, pRePagServer->ucInfo));
						if(StrContainLeft(vasSuch->c_Str(), vasSuch->Length(), vasDBParam->c_Str(), vasDBParam->Length()))
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle); break;
				case FT_FLOAT:
					pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						*vk4Such = *(float*)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &fSuch, pRePagServer->ucInfo);
						Comma4toStringA(vasSuch, vk4Such, 4);
						if(StrContainLeft(vasSuch->c_Str(), vasSuch->Length(), vasDBParam->c_Str(), vasDBParam->Length()))
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle);	break;
				case FT_DOUBLE:
					pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						*vk4Such = *(double*)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &dSuch, pRePagServer->ucInfo);
						Comma4toStringA(vasSuch, vk4Such, 4);
						if(StrContainLeft(vasSuch->c_Str(), vasSuch->Length(), vasDBParam->c_Str(), vasDBParam->Length()))
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle); break;
				case FT_COMMA4:
					pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						Comma4toStringA(vasSuch, (COComma4*)FeldWertKomma4S(ucTabelle, pvDatenSatz, ucSuchSpalte, vk4Such, pRePagServer->ucInfo), 4);
						if(StrContainLeft(vasSuch->c_Str(), vasSuch->Length(), vasDBParam->c_Str(), vasDBParam->Length()))
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle);	break;
				case FT_COMMA4_80:
					pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						Comma4_80toStringA(vasSuch, (COComma4_80*)FeldWertKomma4_80S(ucTabelle, pvDatenSatz, ucSuchSpalte, vk4gSuch, pRePagServer->ucInfo), 4);
						if(StrContainLeft(vasSuch->c_Str(), vasSuch->Length(), vasDBParam->c_Str(), vasDBParam->Length()))
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle);	break;
				case FT_DATE:
				case FT_TIME:
					pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						FeldWertZeitS(ucTabelle, pvDatenSatz, ucSuchSpalte, vzSuch, pRePagServer->ucInfo)->StrDateTime(vasSuch);
						if(StrContainLeft(vasSuch->c_Str(), vasSuch->Length(), vasDBParam->c_Str(), vasDBParam->Length()))
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle);	break;
			} break;
    case 3:
			switch(FeldTyp(vstTabellen[ucTabelle].vucStatusSpalten[ucSuchSpalte])){
				case FT_SHORTSTR:
					pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						FeldWertStringS(ucTabelle, pvDatenSatz, ucSuchSpalte, vasSuch, pRePagServer->ucInfo);
						if(StrContain(vasSuch->c_Str(), vasSuch->Length(), vasDBParam->c_Str(), vasDBParam->Length()))
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle);	break;
				case FT_BYTE:
				case FT_BOOL:
					pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						*vasSuch = ULONGtoCHAR(c21Zahl, *(PBYTE)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &ucSuch, pRePagServer->ucInfo));
						if(StrContain(vasSuch->c_Str(), vasSuch->Length(), vasDBParam->c_Str(), vasDBParam->Length()))
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle);	break;
				case FT_CHAR:
					pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						*vasSuch = LONGtoCHAR(c21Zahl, *(PCHAR)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &cSuch, pRePagServer->ucInfo));
						if(StrContain(vasSuch->c_Str(), vasSuch->Length(), vasDBParam->c_Str(), vasDBParam->Length()))
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle);	break;
				case FT_SHORT:
					pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						*vasSuch = LONGtoCHAR(c21Zahl, *(PSHORT)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &sSuch, pRePagServer->ucInfo));
						if(StrContain(vasSuch->c_Str(), vasSuch->Length(), vasDBParam->c_Str(), vasDBParam->Length()))
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle);	break;
				case FT_USHORT:
					pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						*vasSuch = ULONGtoCHAR(c21Zahl, *(PUSHORT)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &usSuch, pRePagServer->ucInfo));
						if(StrContain(vasSuch->c_Str(), vasSuch->Length(), vasDBParam->c_Str(), vasDBParam->Length()))
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle); break;
				case FT_LONG:
					pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						*vasSuch = LONGtoCHAR(c21Zahl, *(PLONG)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &lSuch, pRePagServer->ucInfo));
						if(StrContain(vasSuch->c_Str(), vasSuch->Length(), vasDBParam->c_Str(), vasDBParam->Length()))
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle); break;
				case FT_ULONG:
					pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						*vasSuch = ULONGtoCHAR(c21Zahl, *(PULONG)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &ulSuch, pRePagServer->ucInfo));
						if(StrContain(vasSuch->c_Str(), vasSuch->Length(), vasDBParam->c_Str(), vasDBParam->Length()))
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle);	break;
				case FT_LONGLONG:
					pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						*vasSuch = LONGLONGtoCHAR(c21Zahl, *(PLONGLONG)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &llSuch, pRePagServer->ucInfo));
						if(StrContain(vasSuch->c_Str(), vasSuch->Length(), vasDBParam->c_Str(), vasDBParam->Length()))
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle);	break;
				case FT_FLOAT:
					pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						*vk4Such = *(float*)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &fSuch, pRePagServer->ucInfo);
						Comma4toStringA(vasSuch, vk4Such, 4);
						if(StrContain(vasSuch->c_Str(), vasSuch->Length(), vasDBParam->c_Str(), vasDBParam->Length()))
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle);	break;
				case FT_DOUBLE:
					pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						*vk4Such = *(double*)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &dSuch, pRePagServer->ucInfo);
						Comma4toStringA(vasSuch, vk4Such, 4);
						if(StrContain(vasSuch->c_Str(), vasSuch->Length(), vasDBParam->c_Str(), vasDBParam->Length()))
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle);	break;
				case FT_COMMA4:
					pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						Comma4toStringA(vasSuch, (COComma4*)FeldWertKomma4S(ucTabelle, pvDatenSatz, ucSuchSpalte, vk4Such, pRePagServer->ucInfo), 4);
						if(StrContain(vasSuch->c_Str(), vasSuch->Length(), vasDBParam->c_Str(), vasDBParam->Length()))
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle); break;
				case FT_COMMA4_80:
					pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						Comma4_80toStringA(vasSuch, (COComma4_80*)FeldWertKomma4_80S(ucTabelle, pvDatenSatz, ucSuchSpalte, vk4gSuch, pRePagServer->ucInfo), 4);
						if(StrContain(vasSuch->c_Str(), vasSuch->Length(), vasDBParam->c_Str(), vasDBParam->Length()))
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle); break;
				case FT_DATE:
				case FT_TIME:
					pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						FeldWertZeitS(ucTabelle, pvDatenSatz, ucSuchSpalte, vzSuch, pRePagServer->ucInfo)->StrDateTime(vasSuch);
						if(StrContain(vasSuch->c_Str(), vasSuch->Length(), vasDBParam->c_Str(), vasDBParam->Length()))
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle);	break;
			} break;
    case 4: 
			pvDatenSatz = ErsterDatenSatz(ucTabelle);
      while(pvDatenSatz){
        for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
        NachsterDatenSatz(ucTabelle, pvDatenSatz);
      }
      DatenSatzEnde(ucTabelle); break;
    case 5:
			switch(FeldTyp(vstTabellen[ucTabelle].vucStatusSpalten[ucSuchSpalte])){
				case FT_SHORTSTR:
					BSTSucheAnfang(ucTabelle);
					if(!BSTSuche(ucTabelle, ucWurzel, pvDatenSatz, vasDBParam, pRePagServer->ucInfo))
						for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
					BSTSucheEnde(ucTabelle); break;
				case FT_BYTE:
				case FT_BOOL:
					vasDBParam->BYTE(ucSuchParam);
					BSTSucheAnfang(ucTabelle);
					if(!BSTSuche(ucTabelle, ucWurzel, pvDatenSatz, &ucSuchParam, pRePagServer->ucInfo))
						for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
					BSTSucheEnde(ucTabelle); break;
				case FT_CHAR:
					vasDBParam->CHAR(cSuchParam);
					BSTSucheAnfang(ucTabelle);
					if(!BSTSuche(ucTabelle, ucWurzel, pvDatenSatz, &cSuchParam, pRePagServer->ucInfo))
						for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
					BSTSucheEnde(ucTabelle); break;
				case FT_SHORT:
					vasDBParam->SHORT(sSuchParam);
					BSTSucheAnfang(ucTabelle);
					if(!BSTSuche(ucTabelle, ucWurzel, pvDatenSatz, &sSuchParam, pRePagServer->ucInfo))
						for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
					BSTSucheEnde(ucTabelle); break;
				case FT_USHORT:
					vasDBParam->USHORT(usSuchParam);
					BSTSucheAnfang(ucTabelle);
					if(!BSTSuche(ucTabelle, ucWurzel, pvDatenSatz, &usSuchParam, pRePagServer->ucInfo))
						for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
					BSTSucheEnde(ucTabelle); break;
				case FT_LONG:
					vasDBParam->LONG(lSuchParam);
					BSTSucheAnfang(ucTabelle);
					if(!BSTSuche(ucTabelle, ucWurzel, pvDatenSatz, &lSuchParam, pRePagServer->ucInfo))
						for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
					BSTSucheEnde(ucTabelle); break;
				case FT_ULONG:
					vasDBParam->ULONG(ulSuchParam);
					BSTSucheAnfang(ucTabelle);
					if(!BSTSuche(ucTabelle, ucWurzel, pvDatenSatz, &ulSuchParam, pRePagServer->ucInfo))
						for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
					BSTSucheEnde(ucTabelle); break;
				case FT_LONGLONG:
					vasDBParam->LONGLONG(llSuchParam);
					BSTSucheAnfang(ucTabelle);
					if(!BSTSuche(ucTabelle, ucWurzel, pvDatenSatz, &llSuchParam, pRePagServer->ucInfo))
						for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
					BSTSucheEnde(ucTabelle); break;
				case FT_FLOAT:
					vasDBParam->FLOAT(fSuchParam);
					BSTSucheAnfang(ucTabelle);
					if(!BSTSuche(ucTabelle, ucWurzel, pvDatenSatz, &fSuchParam, pRePagServer->ucInfo))
						for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
					BSTSucheEnde(ucTabelle); break;
				case FT_DOUBLE:
					vasDBParam->DOUBLE(dSuchParam);
					BSTSucheAnfang(ucTabelle);
					if(!BSTSuche(ucTabelle, ucWurzel, pvDatenSatz, &dSuchParam, pRePagServer->ucInfo))
						for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
					BSTSucheEnde(ucTabelle); break;
				case FT_COMMA4:
					vasDBParam->COMMA4(vk4SuchVon); vk4SuchVon->Read(c21Zahl);
					BSTSucheAnfang(ucTabelle);
					if(!BSTSuche(ucTabelle, ucSuchSpalte, pvDatenSatz, c21Zahl, pRePagServer->ucInfo))
						for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
					BSTSucheEnde(ucTabelle); break;
				case FT_COMMA4_80:
					vasDBParam->COMMA4_80(vk4gSuchVon); vk4gSuchVon->Read(c21Zahl);
					BSTSucheAnfang(ucTabelle);
					if(!BSTSuche(ucTabelle, ucSuchSpalte, pvDatenSatz, c21Zahl, pRePagServer->ucInfo))
						for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
					BSTSucheEnde(ucTabelle); break;
				case FT_DATE:
				case FT_TIME:
					*vzSuchVon = vasDBParam->c_Str(); vzSuchVon->Read(c21Zahl);
					BSTSucheAnfang(ucTabelle);
					if(!BSTSuche(ucTabelle, ucSuchSpalte, pvDatenSatz, c21Zahl, pRePagServer->ucInfo))
						for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
					BSTSucheEnde(ucTabelle); break;
			} break;
    case 6:
			switch(FeldTyp(vstTabellen[ucTabelle].vucStatusSpalten[ucSuchSpalte])){
				case FT_SHORTSTR:
					BSTSucheAnfang(ucTabelle);
					if(!BSTSuche(ucTabelle, ucWurzel, pvDatenSatz, vasDBParam, pRePagServer->ucInfo)){
						do{
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
							NachsterDatenSatz(ucTabelle, pvDatenSatz);
						}
						while(*FeldWertStringS(ucTabelle, pvDatenSatz, ucSuchSpalte, vasSuch, pRePagServer->ucInfo) == *vasDBParam);
					}
					BSTSucheEnde(ucTabelle); break;
				case FT_BYTE:
				case FT_BOOL:
					vasDBParam->BYTE(ucSuchParam);
					BSTSucheAnfang(ucTabelle);
					if(!BSTSuche(ucTabelle, ucWurzel, pvDatenSatz, &ucSuchParam, pRePagServer->ucInfo)){
						do{
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
							NachsterDatenSatz(ucTabelle, pvDatenSatz);
						}
						while(*(PBYTE)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &ucSuch, pRePagServer->ucInfo) == ucSuchParam);
					}
					BSTSucheEnde(ucTabelle); break;
				case FT_CHAR:
					vasDBParam->CHAR(cSuchParam);
					BSTSucheAnfang(ucTabelle);
					if(!BSTSuche(ucTabelle, ucWurzel, pvDatenSatz, &cSuchParam, pRePagServer->ucInfo)){
						do{
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
							NachsterDatenSatz(ucTabelle, pvDatenSatz);
						}
						while(*(PCHAR)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &cSuch, pRePagServer->ucInfo) == cSuchParam);
					}
					BSTSucheEnde(ucTabelle); break;
				case FT_SHORT:
					vasDBParam->SHORT(sSuchParam);
					BSTSucheAnfang(ucTabelle);
					if(!BSTSuche(ucTabelle, ucWurzel, pvDatenSatz, &sSuchParam, pRePagServer->ucInfo)){
						do{
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
							NachsterDatenSatz(ucTabelle, pvDatenSatz);
						}
						while(*(PSHORT)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &sSuch, pRePagServer->ucInfo) == sSuchParam);
					}
					BSTSucheEnde(ucTabelle); break;
				case FT_USHORT:
					vasDBParam->USHORT(usSuchParam);
					BSTSucheAnfang(ucTabelle);
					if(!BSTSuche(ucTabelle, ucWurzel, pvDatenSatz, &usSuchParam, pRePagServer->ucInfo)){
						do{
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
							NachsterDatenSatz(ucTabelle, pvDatenSatz);
						}
						while(*(PUSHORT)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &usSuch, pRePagServer->ucInfo) == usSuchParam);
					}
					BSTSucheEnde(ucTabelle); break;
				case FT_LONG:
					vasDBParam->LONG(lSuchParam);
					BSTSucheAnfang(ucTabelle);
					if(!BSTSuche(ucTabelle, ucWurzel, pvDatenSatz, &lSuchParam, pRePagServer->ucInfo)){
						do{
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
							NachsterDatenSatz(ucTabelle, pvDatenSatz);
						}
						while(*(PLONG)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &lSuch, pRePagServer->ucInfo) == lSuchParam);
					}
					BSTSucheEnde(ucTabelle); break;
				case FT_ULONG:
					vasDBParam->ULONG(ulSuchParam);
					BSTSucheAnfang(ucTabelle);
					if(!BSTSuche(ucTabelle, ucWurzel, pvDatenSatz, &ulSuchParam, pRePagServer->ucInfo)){
						do{
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
							NachsterDatenSatz(ucTabelle, pvDatenSatz);
						}
						while(*(PULONG)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &ulSuch, pRePagServer->ucInfo) == ulSuchParam);
					}
					BSTSucheEnde(ucTabelle); break;
				case FT_LONGLONG:
					vasDBParam->LONGLONG(llSuchParam);
					BSTSucheAnfang(ucTabelle);
					if(!BSTSuche(ucTabelle, ucWurzel, pvDatenSatz, &llSuchParam, pRePagServer->ucInfo)){
						do{
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
							NachsterDatenSatz(ucTabelle, pvDatenSatz);
						}
						while(*(PLONGLONG)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &llSuch, pRePagServer->ucInfo) == llSuchParam);
					}
					BSTSucheEnde(ucTabelle); break;
				case FT_FLOAT:
					vasDBParam->FLOAT(fSuchParam);
					BSTSucheAnfang(ucTabelle);
					if(!BSTSuche(ucTabelle, ucWurzel, pvDatenSatz, &fSuchParam, pRePagServer->ucInfo)){
						do{
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
							NachsterDatenSatz(ucTabelle, pvDatenSatz);
						}
						while(*(PFLOAT)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &fSuch, pRePagServer->ucInfo) == fSuchParam);
					}
					BSTSucheEnde(ucTabelle); break;
				case FT_DOUBLE:
					vasDBParam->DOUBLE(dSuchParam);
					BSTSucheAnfang(ucTabelle);
					if(!BSTSuche(ucTabelle, ucWurzel, pvDatenSatz, &dSuchParam, pRePagServer->ucInfo)){
						do{
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
							NachsterDatenSatz(ucTabelle, pvDatenSatz);
						}
						while(*(double*)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &dSuch, pRePagServer->ucInfo) == dSuchParam);
					}
					BSTSucheEnde(ucTabelle); break;
				case FT_COMMA4:
					vasDBParam->COMMA4(vk4SuchVon); vk4SuchVon->Read(c21Zahl);
					BSTSucheAnfang(ucTabelle);
					if(!BSTSuche(ucTabelle, ucSuchSpalte, pvDatenSatz, c21Zahl, pRePagServer->ucInfo)){
						do{
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
							NachsterDatenSatz(ucTabelle, pvDatenSatz);
						}
						while(*FeldWertKomma4S(ucTabelle, pvDatenSatz, ucSuchSpalte, vk4Such, pRePagServer->ucInfo) == *vk4SuchVon);
					}
					BSTSucheEnde(ucTabelle); break;
				case FT_COMMA4_80:
					vasDBParam->COMMA4_80(vk4gSuchVon); vk4gSuchVon->Read(c21Zahl);
					BSTSucheAnfang(ucTabelle);
					if(!BSTSuche(ucTabelle, ucSuchSpalte, pvDatenSatz, c21Zahl, pRePagServer->ucInfo)){
						do{
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
							NachsterDatenSatz(ucTabelle, pvDatenSatz);
						}
						while(*FeldWertKomma4_80S(ucTabelle, pvDatenSatz, ucSuchSpalte, vk4gSuch, pRePagServer->ucInfo) == *vk4gSuchVon);
					}
					BSTSucheEnde(ucTabelle); break;
				case FT_DATE:
				case FT_TIME:
					*vzSuchVon = vasDBParam->c_Str(); vzSuchVon->Read(c21Zahl);
					BSTSucheAnfang(ucTabelle);
					if(!BSTSuche(ucTabelle, ucSuchSpalte, pvDatenSatz, c21Zahl, pRePagServer->ucInfo)){
						do{
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
							NachsterDatenSatz(ucTabelle, pvDatenSatz);
						}
						while(*FeldWertZeitS(ucTabelle, pvDatenSatz, ucSuchSpalte, vzSuch, pRePagServer->ucInfo) == *vzSuchVon);
					}
					BSTSucheEnde(ucTabelle); break;
			} break;
    case 7:
			switch(FeldTyp(vstTabellen[ucTabelle].vucStatusSpalten[ucSuchSpalte])){
				case FT_SHORTSTR:
					pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						FeldWertStringS(ucTabelle, pvDatenSatz, ucSuchSpalte, vasSuch, pRePagServer->ucInfo);
						if(StrCompare(vasSuch->c_Str(), vasSuch->Length(), vasDBParam->c_Str(), vasDBParam->Length()) == -1)
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle);	break;
				case FT_BYTE:
				case FT_BOOL:
					vasDBParam->BYTE(ucSuchParam);	pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						if(*(PBYTE)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &ucSuch, pRePagServer->ucInfo) > ucSuchParam)
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle);	break;
				case FT_CHAR: 
					vasDBParam->CHAR(cSuchParam); pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						if(*(PCHAR)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &cSuch, pRePagServer->ucInfo) > cSuchParam)
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle);	break;
				case FT_SHORT:
					vasDBParam->SHORT(sSuchParam); pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						if(*(PSHORT)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &sSuch, pRePagServer->ucInfo) > sSuchParam)
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle);	break;
				case FT_USHORT:
					vasDBParam->USHORT(usSuchParam); pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						if(*(PUSHORT)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &usSuch, pRePagServer->ucInfo) > usSuchParam)
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle);	break;
				case FT_LONG:
					vasDBParam->LONG(lSuchParam); pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						if(*(PLONG)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &lSuch, pRePagServer->ucInfo) > lSuchParam)
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle); break;
				case FT_ULONG:
					vasDBParam->ULONG(ulSuchParam); pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						if(*(PULONG)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &ulSuch, pRePagServer->ucInfo) > ulSuchParam)
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle); break;
				case FT_LONGLONG:
					vasDBParam->LONGLONG(llSuchParam); pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						if(*(PLONGLONG)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &llSuch, pRePagServer->ucInfo) > llSuchParam)
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle); break;
				case FT_FLOAT: 
					vasDBParam->FLOAT(fSuchParam); pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						if(*(float*)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &fSuch, pRePagServer->ucInfo) > fSuchParam)
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle);	break;
				case FT_DOUBLE:
					vasDBParam->DOUBLE(dSuchParam); pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						if(*(double*)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &dSuch, pRePagServer->ucInfo) > dSuchParam)
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle); break;
				case FT_COMMA4:
					vasDBParam->COMMA4(vk4SuchVon); pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						if(*(COComma4*)FeldWertKomma4S(ucTabelle, pvDatenSatz, ucSuchSpalte, vk4Such, pRePagServer->ucInfo) > *vk4SuchVon)
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle);	break;
				case FT_COMMA4_80:
					vasDBParam->COMMA4_80(vk4gSuchVon); pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						if(*(COComma4_80*)FeldWertKomma4_80S(ucTabelle, pvDatenSatz, ucSuchSpalte, vk4gSuch, pRePagServer->ucInfo) > *vk4gSuchVon)
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle);	break;
				case FT_DATE:
				case FT_TIME:
					*vzSuchVon = vasDBParam->c_Str(); pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						if(*(COTime*)FeldWertZeitS(ucTabelle, pvDatenSatz, ucSuchSpalte, vzSuch, pRePagServer->ucInfo) > *vzSuchVon)
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle);	break;
			} break;
    case 8:
			switch(FeldTyp(vstTabellen[ucTabelle].vucStatusSpalten[ucSuchSpalte])){
				case FT_SHORTSTR:
					pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						FeldWertStringS(ucTabelle, pvDatenSatz, ucSuchSpalte, vasSuch, pRePagServer->ucInfo);
						if(StrCompare(vasSuch->c_Str(), vasSuch->Length(), vasDBParam->c_Str(), vasDBParam->Length()) == 1)
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle);	break;
				case FT_BYTE:
				case FT_BOOL:
					vasDBParam->BYTE(ucSuchParam);	pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						if(*(PBYTE)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &ucSuch, pRePagServer->ucInfo) < ucSuchParam)
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle);	break;
				case FT_CHAR:
					vasDBParam->CHAR(cSuchParam); pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						if(*(PCHAR)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &cSuch, pRePagServer->ucInfo) < cSuchParam)
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle);	break;
				case FT_SHORT:
					vasDBParam->SHORT(sSuchParam); pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						if(*(PSHORT)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &sSuch, pRePagServer->ucInfo) < sSuchParam)
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle);	break;
				case FT_USHORT:
					vasDBParam->USHORT(usSuchParam); pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						if(*(PUSHORT)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &usSuch, pRePagServer->ucInfo) < usSuchParam)
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle);	break;
				case FT_LONG:
					vasDBParam->LONG(lSuchParam); pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						if(*(PLONG)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &lSuch, pRePagServer->ucInfo) < lSuchParam)
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle); break;
				case FT_ULONG:
					vasDBParam->ULONG(ulSuchParam); pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						if(*(PULONG)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &ulSuch, pRePagServer->ucInfo) < ulSuchParam)
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle); break;
				case FT_LONGLONG:
					vasDBParam->LONGLONG(llSuchParam); pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						if(*(PLONGLONG)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &llSuch, pRePagServer->ucInfo) < llSuchParam)
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle); break;
				case FT_FLOAT:
					vasDBParam->FLOAT(fSuchParam); pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						if(*(float*)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &fSuch, pRePagServer->ucInfo) < fSuchParam)
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle);	break;
				case FT_DOUBLE:
					vasDBParam->DOUBLE(dSuchParam); pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						if(*(double*)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &dSuch, pRePagServer->ucInfo) < dSuchParam)
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle); break;
				case FT_COMMA4:
					vasDBParam->COMMA4(vk4SuchVon); pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						if(*(COComma4*)FeldWertKomma4S(ucTabelle, pvDatenSatz, ucSuchSpalte, vk4Such, pRePagServer->ucInfo) < *vk4SuchVon)
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle);	break;
				case FT_COMMA4_80:
					vasDBParam->COMMA4_80(vk4gSuchVon); pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						if(*(COComma4_80*)FeldWertKomma4_80S(ucTabelle, pvDatenSatz, ucSuchSpalte, vk4gSuch, pRePagServer->ucInfo) < *vk4gSuchVon)
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle);	break;
				case FT_DATE:
				case FT_TIME:
					*vzSuchVon = vasDBParam->c_Str(); pvDatenSatz = ErsterDatenSatz(ucTabelle);
					while(pvDatenSatz){
						if(*(COTime*)FeldWertZeitS(ucTabelle, pvDatenSatz, ucSuchSpalte, vzSuch, pRePagServer->ucInfo) < *vzSuchVon)
							for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
						NachsterDatenSatz(ucTabelle, pvDatenSatz);
					}
					DatenSatzEnde(ucTabelle);	break;
			} break;
    case 9:
			ucPosition = (BYTE)vasDBParam->SearchCharacters("&");
      switch(FeldTyp(vstTabellen[ucTabelle].vucStatusSpalten[ucSuchSpalte])){
        case FT_BYTE:
        case FT_BOOL:
					vasDBParam->SubString(vasSuch, 1, ucPosition - 1)->BYTE(ucSuchParam);
          vasDBParam->SubString(vasSuch, ucPosition + 1, vasDBParam->Length())->BYTE(ucSuchParam_1);
          pvDatenSatz = ErsterDatenSatz(ucTabelle);
          while(pvDatenSatz){
            if(*(PBYTE)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &ucSuch, pRePagServer->ucInfo) >= ucSuchParam	&& ucSuch <= ucSuchParam_1)
              for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
            NachsterDatenSatz(ucTabelle, pvDatenSatz);
          }
          DatenSatzEnde(ucTabelle);	break;
        case FT_CHAR:
					vasDBParam->SubString(vasSuch, 1, ucPosition - 1)->CHAR(cSuchParam);
          vasDBParam->SubString(vasSuch, ucPosition + 1, vasDBParam->Length())->CHAR(cSuchParam_1);
          pvDatenSatz = ErsterDatenSatz(ucTabelle);
          while(pvDatenSatz){
            if(*(PCHAR)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &cSuch, pRePagServer->ucInfo) >= cSuchParam && cSuch <= cSuchParam_1)
              for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
            NachsterDatenSatz(ucTabelle, pvDatenSatz);
          }
          DatenSatzEnde(ucTabelle);	break;
        case FT_SHORT:
					vasDBParam->SubString(vasSuch, 1, ucPosition - 1)->SHORT(sSuchParam);
          vasDBParam->SubString(vasSuch, ucPosition + 1, vasDBParam->Length())->SHORT(sSuchParam_1);
          pvDatenSatz = ErsterDatenSatz(ucTabelle);
          while(pvDatenSatz){
            if(*(PSHORT)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &sSuch, pRePagServer->ucInfo) >= sSuchParam && sSuch <= sSuchParam_1)
              for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
            NachsterDatenSatz(ucTabelle, pvDatenSatz);
          }
          DatenSatzEnde(ucTabelle);	break;
        case FT_USHORT:
					vasDBParam->SubString(vasSuch, 1, ucPosition - 1)->USHORT(usSuchParam);
          vasDBParam->SubString(vasSuch, ucPosition + 1, vasDBParam->Length())->USHORT(usSuchParam_1);
          pvDatenSatz = ErsterDatenSatz(ucTabelle);
          while(pvDatenSatz){
            if(*(PUSHORT)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &usSuch, pRePagServer->ucInfo) >= usSuchParam && usSuch <= usSuchParam_1)
              for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
            NachsterDatenSatz(ucTabelle, pvDatenSatz);
          }
          DatenSatzEnde(ucTabelle);	break;
        case FT_LONG:
					vasDBParam->SubString(vasSuch, 1, ucPosition - 1)->LONG(lSuchParam);
          vasDBParam->SubString(vasSuch, ucPosition + 1, vasDBParam->Length())->LONG(lSuchParam_1);
          pvDatenSatz = ErsterDatenSatz(ucTabelle);
          while(pvDatenSatz){
            if(*(PLONG)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &lSuch, pRePagServer->ucInfo) >= lSuchParam && lSuch <= lSuchParam_1)
              for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
            NachsterDatenSatz(ucTabelle, pvDatenSatz);
          }
          DatenSatzEnde(ucTabelle); break;
        case FT_ULONG: 
					vasDBParam->SubString(vasSuch, 1, ucPosition - 1)->ULONG(ulSuchParam);
          vasDBParam->SubString(vasSuch, ucPosition + 1, vasDBParam->Length())->ULONG(ulSuchParam_1);
          pvDatenSatz = ErsterDatenSatz(ucTabelle);
          while(pvDatenSatz){
            if(*(PULONG)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &ulSuch, pRePagServer->ucInfo) >= ulSuchParam && ulSuch <= ulSuchParam_1)
              for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
            NachsterDatenSatz(ucTabelle, pvDatenSatz);
          }
          DatenSatzEnde(ucTabelle); break;
        case FT_LONGLONG:
					vasDBParam->SubString(vasSuch, 1, ucPosition - 1)->LONGLONG(llSuchParam);
          vasDBParam->SubString(vasSuch, ucPosition + 1, vasDBParam->Length())->LONGLONG(llSuchParam_1);
          pvDatenSatz = ErsterDatenSatz(ucTabelle);
          while(pvDatenSatz){
            if(*(PLONGLONG)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &llSuch, pRePagServer->ucInfo) >= llSuchParam && llSuch <= llSuchParam_1)
              for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
            NachsterDatenSatz(ucTabelle, pvDatenSatz);
          }
          DatenSatzEnde(ucTabelle); break;
        case FT_FLOAT:
					vasDBParam->SubString(vasSuch, 1, ucPosition - 1)->FLOAT(fSuchParam);
          vasDBParam->SubString(vasSuch, ucPosition + 1, vasDBParam->Length())->FLOAT(fSuchParam_1);
          pvDatenSatz = ErsterDatenSatz(ucTabelle);
          while(pvDatenSatz){
            if(*(float*)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &fSuch, pRePagServer->ucInfo) >= fSuchParam && fSuch <= fSuchParam_1)
              for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
            NachsterDatenSatz(ucTabelle, pvDatenSatz);
          }
          DatenSatzEnde(ucTabelle);	break;
        case FT_DOUBLE:
					vasDBParam->SubString(vasSuch, 1, ucPosition - 1)->DOUBLE(dSuchParam);
          vasDBParam->SubString(vasSuch, ucPosition + 1, vasDBParam->Length())->DOUBLE(dSuchParam_1);
          pvDatenSatz = ErsterDatenSatz(ucTabelle);
          while(pvDatenSatz){
            if(*(double*)FeldWertS(ucTabelle, pvDatenSatz, ucSuchSpalte, &dSuch, pRePagServer->ucInfo) >= dSuchParam && dSuch <= dSuchParam_1)
              for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
            NachsterDatenSatz(ucTabelle, pvDatenSatz);
          }
          DatenSatzEnde(ucTabelle); break;
        case FT_COMMA4:
					vasDBParam->SubString(vasSuch, 1, ucPosition - 1)->COMMA4(vk4SuchVon);
          vasDBParam->SubString(vasSuch, ucPosition + 1, vasDBParam->Length())->COMMA4(vk4SuchBis);
          pvDatenSatz = ErsterDatenSatz(ucTabelle);
          while(pvDatenSatz){
            if(*(COComma4*)FeldWertKomma4S(ucTabelle, pvDatenSatz, ucSuchSpalte, vk4Such, pRePagServer->ucInfo) >= *vk4SuchVon && *vk4Such <= *vk4SuchBis)
              for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
            NachsterDatenSatz(ucTabelle, pvDatenSatz);
          }
          DatenSatzEnde(ucTabelle);	break;
        case FT_COMMA4_80:
					vasDBParam->SubString(vasSuch, 1, ucPosition - 1)->COMMA4_80(vk4gSuchVon);
          vasDBParam->SubString(vasSuch, ucPosition + 1, vasDBParam->Length())->COMMA4_80(vk4gSuchBis);
          pvDatenSatz = ErsterDatenSatz(ucTabelle);
          while(pvDatenSatz){
            if(*(COComma4_80*)FeldWertKomma4_80S(ucTabelle, pvDatenSatz, ucSuchSpalte, vk4gSuch, pRePagServer->ucInfo) >= *vk4gSuchVon && *vk4gSuch <= *vk4gSuchBis)
              for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
            NachsterDatenSatz(ucTabelle, pvDatenSatz);
          }
          DatenSatzEnde(ucTabelle);	break;
        case FT_DATE:
        case FT_TIME:
					*vzSuchVon = vasDBParam->SubString(vasSuch, 1, ucPosition - 1)->c_Str();
          *vzSuchBis = vasDBParam->SubString(vasSuch, ucPosition + 1, vasDBParam->Length())->c_Str();
          pvDatenSatz = ErsterDatenSatz(ucTabelle);
          while(pvDatenSatz){
            if(*(COTime*)FeldWertZeitS(ucTabelle, pvDatenSatz, ucSuchSpalte, vzSuch, pRePagServer->ucInfo) > *vzSuchVon && *vzSuch < *vzSuchBis)
              for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++) FeldWertS(ucTabelle, pvDatenSatz, ucSpalte, pRePagServer);
            NachsterDatenSatz(ucTabelle, pvDatenSatz);
          }
          DatenSatzEnde(ucTabelle);	break;
      }
      break;
  }
  if(pRePagServer->ucInfo) FehlerEintrag(pBasisServer->asName, "DBEngine_TabSuchen", pRePagServer->ucInfo);
  VMFreiV(vk4Such); VMFreiV(vk4SuchVon); VMFreiV(vk4SuchBis); VMFreiV(vk4gSuch); VMFreiV(vk4gSuchVon); VMFreiV(vk4gSuchBis);
  VMFreiV(vzSuch); VMFreiV(vzSuchVon); VMFreiV(vzSuchBis); VMFreiV(vasSuch);
  return pRePagServer->ucInfo;
}
//------------------------------------------------------------------------------------------------------------------------------------------
VMBLOCK __vectorcall COBasisServer::LeseFeld(_In_ unsigned char& ucTabelle, _In_ void* pvDatenSatz, _In_ unsigned char& ucSpalte, _In_ BYTE& ucInfo)
{
  if(_Datenfeld.ulLange){
    char cVersuche = 4; HANDLE hDatei; LARGE_INTEGER liBytes_Datei_dpd; _Datenfeld.vbWert = VMBlock(vmDBFelder, _Datenfeld.ulLange);
    do{
			ucInfo = DB_KEINFEHLER;
      if(INVALID_HANDLE_VALUE != (hDatei = CreateFile(vstTabellen[ucTabelle].vbDateiName_dbd, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,
                                                      FILE_FLAG_OVERLAPPED | FILE_ATTRIBUTE_NORMAL, NULL))){
        if(vstTabellen[ucTabelle].ucAttribute & AT_CRYPT){
          if(!GetFileSizeEx(hDatei, &liBytes_Datei_dpd)){ ucInfo = DB_DATEIFEHLER; goto Error; }

          VMBLOCK vbDatei_dpd = VMBlock(liBytes_Datei_dpd.LowPart);
          if(LeseDatei(hDatei, vbDatei_dpd, liBytes_Datei_dpd.LowPart, 0, ucInfo)){ VMFrei(vbDatei_dpd); goto Error; }

          VMBLOCK vbDatei_Decrypt = NULL;
          if(!DeCryptDatei(vbDatei_dpd, vbDatei_Decrypt, liBytes_Datei_dpd)){
            if(vbDatei_Decrypt) VMFrei(vbDatei_Decrypt);
            VMFrei(vbDatei_dpd); ucInfo = DB_CRYPTFEHLER; goto Error;
          }
          MemCopy(_Datenfeld.vbWert, &vbDatei_Decrypt[_Datensatz->vstDBFelder[ucSpalte].lPosition], _Datenfeld.ulLange);
          VMFrei(vbDatei_dpd); VMFrei(vbDatei_Decrypt);
        }
        else{
          if(LeseDatei(hDatei, _Datenfeld.vbWert, _Datenfeld.ulLange, _Datensatz->vstDBFelder[ucSpalte].lPosition, ucInfo)) goto Error;
        }
        CloseHandle(hDatei); ucInfo = DB_KEINFEHLER; break;
      }
Error:
      if(hDatei != INVALID_HANDLE_VALUE) CloseHandle(hDatei);
      if(--cVersuche == 0){
        VMFreiS(vmDBFelder, _Datenfeld.vbWert); _Datenfeld.vbWert = nullptr;
        COStringA asEintrag(cDBEngine); asEintrag += "LeseFeld /Fehler: "; asEintrag += cKeinLesezugriff;
				asEintrag += vstTabellen[ucTabelle].vbDateiName_dbd; FehlerEintrag(pBasisServer->asName, asEintrag.c_Str(), ucInfo);
      }
      Sleep(1000);
    }
    while(cVersuche);
  }
  return _Datenfeld.vbWert;
}
//------------------------------------------------------------------------------------------------------------------------------------------
BYTE __vectorcall COBasisServer::LeseFeldDatei(_In_ unsigned char& ucTabelle, _In_ void* pvDatenSatz, _In_ unsigned char& ucSpalte, _Inout_ BYTE& ucInfo)
{
  if(_Datenfeld.ulLange){
    HANDLE hDatei; char cVersuche = 4; VMBLOCK vbDatei = NULL; LARGE_INTEGER liBytes_Datei_dpd; VMBLOCK vbDateiinfo = VMBlock(_Datenfeld.ulLange);
    do{
			ucInfo = DB_KEINFEHLER;
      if(INVALID_HANDLE_VALUE != (hDatei = CreateFile(vstTabellen[ucTabelle].vbDateiName_dbd, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,
                                                      FILE_FLAG_OVERLAPPED | FILE_ATTRIBUTE_NORMAL, NULL))){
        if(vstTabellen[ucTabelle].ucAttribute & AT_CRYPT){
          if(!GetFileSizeEx(hDatei, &liBytes_Datei_dpd)){ ucInfo = DB_DATEIFEHLER; goto Error; }

          VMBLOCK vbDatei_dpd = VMBlock(liBytes_Datei_dpd.LowPart);
          if(LeseDatei(hDatei, vbDatei_dpd, liBytes_Datei_dpd.LowPart, 0, ucInfo)){ VMFrei(vbDatei_dpd); goto Error; }

          VMBLOCK vbDatei_Decrypt = NULL;
          if(!DeCryptDatei(vbDatei_dpd, vbDatei_Decrypt, liBytes_Datei_dpd)){
            if(vbDatei_Decrypt) VMFrei(vbDatei_Decrypt);
            VMFrei(vbDatei_dpd); ucInfo = DB_CRYPTFEHLER; goto Error;
          }
          MemCopy(vbDateiinfo, &vbDatei_Decrypt[_Datensatz->vstDBFelder[ucSpalte].lPosition], _Datenfeld.ulLange);
          VMFrei(vbDatei_dpd); VMFrei(vbDatei_Decrypt);
        }
        else{ if(LeseDatei(hDatei, vbDateiinfo, _Datenfeld.ulLange, _Datensatz->vstDBFelder[ucSpalte].lPosition, ucInfo)) goto Error; }
        CloseHandle(hDatei);

        if(FeldTyp(vstTabellen[ucTabelle].vucStatusSpalten[ucSpalte]) == FT_SMALLIMAGE){
          _Datenfeld.vbWert = VMBlock(vmDBFelder, _Datenfeld.ulLange + *(PUSHORT)vbDateiinfo);
          MemCopy(_Datenfeld.vbWert, vbDateiinfo, _Datenfeld.ulLange);
          vbDatei = VMBlock(vasExternDateipfad->Length() + _Datenfeld.ulLange - 2);
          vbDatei[vasExternDateipfad->Length() + _Datenfeld.ulLange - 3] = 0;
          MemCopy(vbDatei, vasExternDateipfad->c_Str(), vasExternDateipfad->Length());
          MemCopy(&vbDatei[vasExternDateipfad->Length()], &vbDateiinfo[3], _Datenfeld.ulLange - 3);
          if(INVALID_HANDLE_VALUE != (hDatei = CreateFile(vbDatei, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,
                                                          FILE_FLAG_OVERLAPPED | FILE_ATTRIBUTE_NORMAL, NULL))){
            if(LeseDatei(hDatei, &_Datenfeld.vbWert[_Datenfeld.ulLange], *(PUSHORT)vbDateiinfo, 0, ucInfo)) goto Error;
          }
          else goto Error;
        }
        else{
          _Datenfeld.vbWert = VMBlock(vmDBFelder, _Datenfeld.ulLange + *(PULONG)vbDateiinfo);
          MemCopy(_Datenfeld.vbWert, vbDateiinfo, _Datenfeld.ulLange);
          vbDatei = VMBlock(vasExternDateipfad->Length() + _Datenfeld.ulLange - 4);
          vbDatei[vasExternDateipfad->Length() + _Datenfeld.ulLange - 5] = 0;
          MemCopy(vbDatei, vasExternDateipfad->c_Str(), vasExternDateipfad->Length());
          MemCopy(&vbDatei[vasExternDateipfad->Length()], &vbDateiinfo[5], _Datenfeld.ulLange - 5);
          if(INVALID_HANDLE_VALUE != (hDatei = CreateFile(vbDatei, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,
                                                          FILE_FLAG_OVERLAPPED | FILE_ATTRIBUTE_NORMAL, NULL))){
            if(LeseDatei(hDatei, &_Datenfeld.vbWert[_Datenfeld.ulLange], *(PULONG)vbDateiinfo, 0, ucInfo)) goto Error;
          }
          else goto Error;
        }
        CloseHandle(hDatei); VMFrei(vbDateiinfo); VMFrei(vbDatei);
      }
      else goto Error;
      ucInfo = DB_KEINFEHLER; break;

Error:
      if(hDatei != INVALID_HANDLE_VALUE) CloseHandle(hDatei);
      if(--cVersuche == 0){
        COStringA asEintrag(cDBEngine); asEintrag += "LeseFeldDatei /Fehler: "; asEintrag += cKeinLesezugriff; 
				asEintrag += vbDatei; FehlerEintrag(pBasisServer->asName, asEintrag.c_Str(), ucInfo);
      }
      if(_Datenfeld.vbWert){ VMFreiS(vmDBFelder, _Datenfeld.vbWert); _Datenfeld.vbWert = NULL; }
      if(vbDatei){ VMFrei(vbDatei); vbDatei = NULL; }
    }
    while(cVersuche);
    if(vbDateiinfo) VMFrei(vbDateiinfo);
  }
  return ucInfo;
}
//------------------------------------------------------------------------------------------------------------------------------------------
VMBLOCK __vectorcall COBasisServer::LeseFeldS(_In_ unsigned char& ucTabelle, _In_ void* pvDatenSatz, _In_ unsigned char& ucSpalte, _Out_ BYTE& ucInfo)
{
  if(_Datenfeld.ulLange){
    char cVersuche = 4; HANDLE hDatei; LARGE_INTEGER liBytes_Datei_dpd; _Datenfeld.vbWert = VMBlockS(vmDBFelder, _Datenfeld.ulLange);
    do{
			ucInfo = DB_KEINFEHLER;
      if(INVALID_HANDLE_VALUE != (hDatei = CreateFile(vstTabellen[ucTabelle].vbDateiName_dbd, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,
                                                      FILE_FLAG_OVERLAPPED | FILE_ATTRIBUTE_NORMAL, NULL))){
        if(vstTabellen[ucTabelle].ucAttribute & AT_CRYPT){
          if(!GetFileSizeEx(hDatei, &liBytes_Datei_dpd)){ ucInfo = DB_DATEIFEHLER; goto Error; }

          VMBLOCK vbDatei_dpd = VMBlock(liBytes_Datei_dpd.LowPart);
          if(LeseDatei(hDatei, vbDatei_dpd, liBytes_Datei_dpd.LowPart, 0, ucInfo)){ VMFrei(vbDatei_dpd); goto Error; }

          VMBLOCK vbDatei_Decrypt = NULL;
          if(!DeCryptDatei(vbDatei_dpd, vbDatei_Decrypt, liBytes_Datei_dpd)){
            if(vbDatei_Decrypt) VMFrei(vbDatei_Decrypt);
            VMFrei(vbDatei_dpd); ucInfo = DB_CRYPTFEHLER; goto Error;
          }
          MemCopy(_Datenfeld.vbWert, &vbDatei_Decrypt[_Datensatz->vstDBFelder[ucSpalte].lPosition], _Datenfeld.ulLange);
          VMFrei(vbDatei_dpd); VMFrei(vbDatei_Decrypt);
        }
        else{ if(LeseDatei(hDatei, _Datenfeld.vbWert, _Datenfeld.ulLange, _Datensatz->vstDBFelder[ucSpalte].lPosition, ucInfo)) goto Error; }

        CloseHandle(hDatei); ucInfo = DB_KEINFEHLER; break;
      }

Error:
      if(hDatei = INVALID_HANDLE_VALUE) CloseHandle(hDatei);
      if(--cVersuche == 0){
        VMFreiS(vmDBFelder, _Datenfeld.vbWert); _Datenfeld.vbWert = nullptr;
        COStringA asEintrag = cDBEngine; asEintrag += "LeseFeld /Fehler: "; asEintrag += cKeinLesezugriff;
				asEintrag += vstTabellen[ucTabelle].vbDateiName_dbd; FehlerEintrag(pBasisServer->asName, asEintrag.c_Str(), ucInfo);
      }
      Sleep(1000);
    }
    while(cVersuche);
  }
  return _Datenfeld.vbWert;
}
//------------------------------------------------------------------------------------------------------------------------------------------
BYTE __vectorcall COBasisServer::LeseFeldDateiS(_In_ unsigned char& ucTabelle, _In_ void* pvDatenSatz, _In_ unsigned char& ucSpalte, _Out_ BYTE& ucInfo)
{
  if(_Datenfeld.ulLange){
    HANDLE hDatei; char cVersuche = 4; VMBLOCK vbDatei = NULL; LARGE_INTEGER liBytes_Datei_dpd; VMBLOCK vbDateiinfo = VMBlock(_Datenfeld.ulLange);
    do{
			ucInfo = DB_KEINFEHLER;
      if(INVALID_HANDLE_VALUE != (hDatei = CreateFile(vstTabellen[ucTabelle].vbDateiName_dbd, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,
                                                      FILE_FLAG_OVERLAPPED | FILE_ATTRIBUTE_NORMAL, NULL))){
        if(vstTabellen[ucTabelle].ucAttribute & AT_CRYPT){
          if(!GetFileSizeEx(hDatei, &liBytes_Datei_dpd)){ ucInfo = DB_DATEIFEHLER; goto Error; }

          VMBLOCK vbDatei_dpd = VMBlock(liBytes_Datei_dpd.LowPart);
          if(LeseDatei(hDatei, vbDatei_dpd, liBytes_Datei_dpd.LowPart, 0, ucInfo)){ VMFrei(vbDatei_dpd); goto Error; }

          VMBLOCK vbDatei_Decrypt = NULL;
          if(!DeCryptDatei(vbDatei_dpd, vbDatei_Decrypt, liBytes_Datei_dpd)){
            if(vbDatei_Decrypt) VMFrei(vbDatei_Decrypt);
            VMFrei(vbDatei_dpd); ucInfo = DB_CRYPTFEHLER; goto Error;
          }
          MemCopy(vbDateiinfo, &vbDatei_Decrypt[_Datensatz->vstDBFelder[ucSpalte].lPosition], _Datenfeld.ulLange);
          VMFrei(vbDatei_dpd); VMFrei(vbDatei_Decrypt);
        }
        else{ if(LeseDatei(hDatei, vbDateiinfo, _Datenfeld.ulLange, _Datensatz->vstDBFelder[ucSpalte].lPosition, ucInfo)) goto Error; }
        CloseHandle(hDatei);

        if(FeldTyp(vstTabellen[ucTabelle].vucStatusSpalten[ucSpalte]) == FT_SMALLIMAGE){
          _Datenfeld.vbWert = VMBlockS(vmDBFelder, _Datenfeld.ulLange + *(PUSHORT)vbDateiinfo);
          MemCopy(_Datenfeld.vbWert, vbDateiinfo, _Datenfeld.ulLange);
          vbDatei = VMBlock(vasExternDateipfad->Length() + _Datenfeld.ulLange - 2);
          vbDatei[vasExternDateipfad->Length() + _Datenfeld.ulLange - 3] = 0;
          MemCopy(vbDatei, vasExternDateipfad->c_Str(), vasExternDateipfad->Length());
          MemCopy(&vbDatei[vasExternDateipfad->Length()], &vbDateiinfo[3], _Datenfeld.ulLange - 3);
          if(INVALID_HANDLE_VALUE != (hDatei = CreateFile(vbDatei, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,
                                                          FILE_FLAG_OVERLAPPED | FILE_ATTRIBUTE_NORMAL, NULL))){
            if(LeseDatei(hDatei, &_Datenfeld.vbWert[_Datenfeld.ulLange], *(PUSHORT)vbDateiinfo, 0, ucInfo)) goto Error;
          }
          else goto Error;
        }
        else{
          _Datenfeld.vbWert = VMBlockS(vmDBFelder, _Datenfeld.ulLange + *(PULONG)vbDateiinfo);
          MemCopy(_Datenfeld.vbWert, vbDateiinfo, _Datenfeld.ulLange);
          vbDatei = VMBlock(vasExternDateipfad->Length() + _Datenfeld.ulLange - 4);
          vbDatei[vasExternDateipfad->Length() + _Datenfeld.ulLange - 5] = 0;
          MemCopy(vbDatei, vasExternDateipfad->c_Str(), vasExternDateipfad->Length());
          MemCopy(&vbDatei[vasExternDateipfad->Length()], &vbDateiinfo[5], _Datenfeld.ulLange - 5);
          if(INVALID_HANDLE_VALUE != (hDatei = CreateFile(vbDatei, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,
                                                          FILE_FLAG_OVERLAPPED | FILE_ATTRIBUTE_NORMAL, NULL))){
            if(LeseDatei(hDatei, &_Datenfeld.vbWert[_Datenfeld.ulLange], *(PULONG)vbDateiinfo, 0, ucInfo)) goto Error;
          }
          else goto Error;
        }
        CloseHandle(hDatei); VMFrei(vbDateiinfo); VMFrei(vbDatei);
      }
      else goto Error;
      ucInfo = DB_KEINFEHLER; break;

Error:
      if(hDatei != INVALID_HANDLE_VALUE) CloseHandle(hDatei);
      if(--cVersuche == 0){
        COStringA asEintrag(cDBEngine); asEintrag += "LeseFeldDatei /Fehler: "; asEintrag += cKeinLesezugriff;
				asEintrag += vbDatei; FehlerEintrag(pBasisServer->asName, asEintrag.c_Str(), ucInfo);
      }
      if(_Datenfeld.vbWert){ VMFreiS(vmDBFelder, _Datenfeld.vbWert); _Datenfeld.vbWert = NULL; }
      if(vbDatei){ VMFrei(vbDatei); vbDatei = NULL; }
    }
    while(cVersuche);
    VMFrei(vbDateiinfo);
  }
  return ucInfo;
}
//------------------------------------------------------------------------------------------------------------------------------------------
__forceinline void __vectorcall COBasisServer::TTLErhohen(unsigned char ucTabelle, void* pvDatenSatz, unsigned char ucSpalte)
{
  EnterCriticalSection(&((STDBSatz*)vstTabellen[ucTabelle].vlTabelle->Element(pvDatenSatz))->csDatensatz);
  if(((STDBSatz*)vstTabellen[ucTabelle].vlTabelle->Element(pvDatenSatz))->vstDBFelder[ucSpalte].ucTTL + DB_STDTTL <= 0xFF){
    ((STDBSatz*)vstTabellen[ucTabelle].vlTabelle->Element(pvDatenSatz))->vstDBFelder[ucSpalte].ucTTL += DB_STDTTL;
  }
}
//------------------------------------------------------------------------------------------------------------------------------------------
#ifndef HCORE
bool __vectorcall COBasisServer::AnderungBackup(VMBLOCK vDSDaten)
{
  ULONG ulAnzahl;
  if(!vthlBckAusgang->ThNumber(ulAnzahl)){
    BYTE ucInfo; COStringA asEintrag;
    STTHServer2DSAndern* thstServer2DSAndern = (STTHServer2DSAndern*)VMBlock(sizeof(STTHServer2DSAndern));
    thstServer2DSAndern->heDSAndern = CreateEvent(NULL, false, false, NULL);
    thstServer2DSAndern->vbDaten = vDSDaten;
    thstServer2DSAndern->ucInfo = DB_KEINFEHLER;
    thstServer2DSAndern->hThread = CreateThread(NULL, 0, thServer2DSAndern, thstServer2DSAndern, CREATE_SUSPENDED, NULL);
    SetThreadPriority(thstServer2DSAndern->hThread, THREAD_PRIORITY_ABOVE_NORMAL);
    ResumeThread(thstServer2DSAndern->hThread);
    if(WaitForSingleObject(thstServer2DSAndern->heDSAndern, DB_SERVER2WARTEN) == WAIT_TIMEOUT) ucInfo = SF_ZEITENDE;
    else ucInfo = thstServer2DSAndern->ucInfo;
    switch(ucInfo){
      case DB_KEINFEHLER			:	CloseHandle(thstServer2DSAndern->heDSAndern); VMFrei(thstServer2DSAndern);
																VMFreiS(vmServer, vDSDaten); return true;
      case DB_GEANDERTEDATEN	:
      case DB_DATEIFEHLER			:	CloseHandle(thstServer2DSAndern->heDSAndern); VMFrei(thstServer2DSAndern);
																VMFreiS(vmServer, vDSDaten); return false;
      case SF_ZEITENDE				:	ThreadTerminate(thstServer2DSAndern->hThread);
											default	:	vthlBckAusgang->ThToEnd(vDSDaten); 
																EnterCriticalSection(&csDBSynchron);
																if(!bDBSynchron){
																	bDBSynchron = true; asEintrag = cDBEngine; asEintrag += "Synchronliste gestartet";
																	FehlerEintrag(pBasisServer->asName, asEintrag.c_Str(), ucInfo);
																}
																LeaveCriticalSection(&csDBSynchron);
																CloseHandle(thstServer2DSAndern->heDSAndern); VMFrei(thstServer2DSAndern);
    }
  }
  else vthlBckAusgang->ThToEnd(vDSDaten);
  return true;
}
#endif
//------------------------------------------------------------------------------------------------------------------------------------------
__forceinline void __vectorcall COBasisServer::ErstelleDatenFelder(unsigned char ucStatusSpalte, ULONG& ulFeldLange, VMBLOCK& vbFeldWert)
{
  switch(FeldTyp(ucStatusSpalte)){
    case FT_BOOL:			   ulFeldLange = BY_BOOL; vbFeldWert = VMBlock(ulFeldLange); break;
    case FT_CHAR:			   ulFeldLange = BY_CHAR; vbFeldWert = VMBlock(ulFeldLange); break;
    case FT_BYTE:			   ulFeldLange = BY_BYTE; vbFeldWert = VMBlock(ulFeldLange); break;
    case FT_SHORT:		   ulFeldLange = BY_SHORT; vbFeldWert = VMBlock(ulFeldLange); break;
    case FT_USHORT:		   ulFeldLange = BY_USHORT; vbFeldWert = VMBlock(ulFeldLange); break;
    case FT_LONG:			   ulFeldLange = BY_LONG; vbFeldWert = VMBlock(ulFeldLange); break;
    case FT_ULONG:		   ulFeldLange = BY_ULONG; vbFeldWert = VMBlock(ulFeldLange); break;
    case FT_LONGLONG:	   ulFeldLange = BY_LONGLONG; vbFeldWert = VMBlock(ulFeldLange); break;
    case FT_FLOAT:		   ulFeldLange = BY_FLOAT; vbFeldWert = VMBlock(ulFeldLange); break;
    case FT_DOUBLE:		   ulFeldLange = BY_DOUBLE; vbFeldWert = VMBlock(ulFeldLange); break;
    case FT_COMMA4:		   ulFeldLange = BY_COMMA4; vbFeldWert = VMBlock(ulFeldLange); break;
    case FT_COMMA4_80:   ulFeldLange = BY_COMMA4_80; vbFeldWert = VMBlock(ulFeldLange); break;
    case FT_DATE: 		   ulFeldLange = BY_DATE; vbFeldWert = VMBlock(ulFeldLange); break;
    case FT_TIME:			   ulFeldLange = BY_TIME; vbFeldWert = VMBlock(ulFeldLange); break;
		case FT_BIT128:			 ulFeldLange = BY_BIT128; vbFeldWert = VMBlock(ulFeldLange); break;
		case FT_BIT256:		   ulFeldLange = BY_BIT256; vbFeldWert = VMBlock(ulFeldLange); break;
    case FT_VIDEO:
    case FT_AUDIO:
    case FT_DOCUMENT:
    case FT_BIGIMAGE:
    case FT_LONGSTR:
    case FT_SMALLIMAGE:
    case FT_MEMOSTR:
    case FT_SHORTSTR:	  ulFeldLange = BY_NULL; vbFeldWert = nullptr; break;
  }
}
//------------------------------------------------------------------------------------------------------------------------------------------
char __vectorcall COBasisServer::FeldVergleich(unsigned char ucStatusSpalte, STFeld& stFeld_1, STFeld& stFeld_2)
{
  char cRichtung = -1;
  if(ucStatusSpalte & FT_SORTUP) cRichtung = 1;
  switch(FeldTyp(ucStatusSpalte)){
    case FT_SHORTSTR:	 return StrCompare(stFeld_1.vbWert, stFeld_1.ulLange, stFeld_2.vbWert, stFeld_2.ulLange) * cRichtung;
    case FT_BOOL:			 if(*(PCHAR)stFeld_1.vbWert == *(PCHAR)stFeld_2.vbWert) return 0;
											 else if(*(PCHAR)stFeld_1.vbWert < *(PCHAR)stFeld_2.vbWert) return -1 * cRichtung;
											 break;
    case FT_CHAR:			 if(*(PCHAR)stFeld_1.vbWert == *(PCHAR)stFeld_2.vbWert) return 0;
											 else if(*(PCHAR)stFeld_1.vbWert < *(PCHAR)stFeld_2.vbWert) return -1 * cRichtung;
											 break;
    case FT_BYTE:			 if(*(PBYTE)stFeld_1.vbWert == *(PBYTE)stFeld_2.vbWert) return 0;
											 else if(*(PBYTE)stFeld_1.vbWert < *(PBYTE)stFeld_2.vbWert) return -1 * cRichtung;
											 break;
    case FT_SHORT:		 if(*(PSHORT)stFeld_1.vbWert == *(PSHORT)stFeld_2.vbWert) return 0;
											 else if(*(PSHORT)stFeld_1.vbWert < *(PSHORT)stFeld_2.vbWert) return -1 * cRichtung;
											 break;
    case FT_USHORT:		 if(*(PUSHORT)stFeld_1.vbWert == *(PUSHORT)stFeld_2.vbWert) return 0;
											 else if(*(PUSHORT)stFeld_1.vbWert == *(PUSHORT)stFeld_2.vbWert) return -1 * cRichtung;
											 break;
    case FT_LONG:			 if(*(PLONG)stFeld_1.vbWert == *(PLONG)stFeld_2.vbWert) return 0;
											 else if(*(PLONG)stFeld_1.vbWert < *(PLONG)stFeld_2.vbWert) return -1 * cRichtung;
											 break;
    case FT_ULONG:		 if(*(PULONG)stFeld_1.vbWert == *(PULONG)stFeld_2.vbWert) return 0;
											 else if(*(PULONG)stFeld_1.vbWert < *(PULONG)stFeld_2.vbWert) return -1 * cRichtung;
											 break;
    case FT_LONGLONG:	 if(*(long long*)stFeld_1.vbWert == *(long long*)stFeld_2.vbWert) return 0;
											 else if(*(long long*)stFeld_1.vbWert < *(long long*)stFeld_2.vbWert) return -1 * cRichtung;
											 break;
    case FT_FLOAT:		 if(*(float*)stFeld_1.vbWert == *(float*)stFeld_2.vbWert) return 0;
											 else if(*(float*)stFeld_1.vbWert < *(float*)stFeld_2.vbWert) return -1 * cRichtung;
											 break;
    case FT_DOUBLE:		 if(*(double*)stFeld_1.vbWert == *(double*)stFeld_2.vbWert) return 0;
											 else if(*(double*)stFeld_1.vbWert < *(double*)stFeld_2.vbWert) return -1 * cRichtung;
										   break;
		case FT_COMMA4:		 return Komma4Vergleich(stFeld_1.vbWert, stFeld_2.vbWert) * cRichtung;
    case FT_COMMA4_80: return Komma4_80Vergleich(stFeld_1.vbWert, stFeld_2.vbWert) * cRichtung;
    case FT_DATE:
    case FT_TIME:
											 return ZeitVergleich(stFeld_1.vbWert, stFeld_2.vbWert) * cRichtung;
		case FT_BIT128:
											 return BIT128Compare(*(BIT128*)stFeld_1.vbWert, *(BIT128*)stFeld_2.vbWert) * cRichtung;
    case FT_VIDEO:
    case FT_AUDIO:
    case FT_DOCUMENT:
    case FT_BIGIMAGE:
    case FT_LONGSTR:
    case FT_SMALLIMAGE:
    case FT_MEMOSTR:	 return 0;
  }
  return + 1 * cRichtung;
}
//------------------------------------------------------------------------------------------------------------------------------------------
char __vectorcall COBasisServer::Komma4Vergleich(char* pcWert_1, char* pcWert_2)
{
  COComma4* vk4Zahl_1 = COComma4V(); COComma4* vk4Zahl_2 = COComma4V(); char cReturn;
  vk4Zahl_1->Write(pcWert_1);
  vk4Zahl_2->Write(pcWert_2);
  cReturn = vk4Zahl_1->Compare(vk4Zahl_2);
  VMFreiV(vk4Zahl_1); VMFreiV(vk4Zahl_2);
  return cReturn;
}
//------------------------------------------------------------------------------------------------------------------------------------------
char __vectorcall COBasisServer::Komma4_80Vergleich(char* pcWert_1, char* pcWert_2)
{
  COComma4_80* vk4gZahl_1 = COComma4_80V(); COComma4_80* vk4gZahl_2 = COComma4_80V(); char cReturn;
  vk4gZahl_1->Write(pcWert_1);
  vk4gZahl_2->Write(pcWert_2);
  cReturn = vk4gZahl_1->Compare(vk4gZahl_2);
  VMFreiV(vk4gZahl_1); VMFreiV(vk4gZahl_2);
  return cReturn;
}
//------------------------------------------------------------------------------------------------------------------------------------------
char __vectorcall COBasisServer::ZeitVergleich(char* pcWert_1, char* pcWert_2)
{
  COTime* vzZahl_1 = COTimeV(); COTime* vzZahl_2 = COTimeV(); char cReturn;
  vzZahl_1->Write(pcWert_1);
  vzZahl_2->Write(pcWert_2);
  cReturn = (char)CompareFileTime(&vzZahl_1->FileTime(), &vzZahl_2->FileTime());
  VMFreiV(vzZahl_1); VMFreiV(vzZahl_2);
  return cReturn;
}
//------------------------------------------------------------------------------------------------------------------------------------------
__forceinline unsigned char __vectorcall COBasisServer::FeldTyp(unsigned char ucStatusSpalte)
{
  ucStatusSpalte <<= 3; ucStatusSpalte >>= 3; return ucStatusSpalte;
}
//------------------------------------------------------------------------------------------------------------------------------------------
void* __vectorcall COBasisServer::ErsterDatenSatz(unsigned char ucTabelle)
{
  TryEnterCriticalSection(&vstTabellen[ucTabelle].csTabelle);
  return vstTabellen[ucTabelle].vlTabelle->IteratorToBegin();
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::ErsterDatenSatz(STDSAndern& stDSAndern)
{
  EnterCriticalSection(&vstTabellen[stDSAndern.ucTabelle].csTabelle);
  stDSAndern.pvDatenSatz = vstTabellen[stDSAndern.ucTabelle].vlTabelle->IteratorToBegin();
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::ErsterDatenSatz(STDSLoschen& stDSLoschen)
{
  EnterCriticalSection(&vstTabellen[stDSLoschen.ucTabelle].csTabelle);
  stDSLoschen.pvDatenSatz = vstTabellen[stDSLoschen.ucTabelle].vlTabelle->IteratorToBegin();
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::NachsterDatenSatz(STDSAndern& stDSAndern)
{
  vstTabellen[stDSAndern.ucTabelle].vlTabelle->NextElement(stDSAndern.pvDatenSatz, stDSAndern.pvLoschenDS);
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::NachsterDatenSatz(STDSLoschen& stDSLoschen)
{
  vstTabellen[stDSLoschen.ucTabelle].vlTabelle->NextElement(stDSLoschen.pvDatenSatz, stDSLoschen.pvVorherigerDS);
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::NachsterDatenSatz(unsigned char ucTabelle, void*& pvDatenSatz)
{
  vstTabellen[ucTabelle].vlTabelle->NextElement(pvDatenSatz);
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::DatenSatzEnde(unsigned char ucTabelle)
{
  LeaveCriticalSection(&vstTabellen[ucTabelle].csTabelle);
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::DatenSatzEnde(STDSAndern& stDSAndern)
{
  LeaveCriticalSection(&vstTabellen[stDSAndern.ucTabelle].csTabelle);
  FelderLoschen(stDSAndern);
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::DatenSatzEnde(STDSLoschen& stDSLoschen)
{
  LeaveCriticalSection(&vstTabellen[stDSLoschen.ucTabelle].csTabelle);
  FelderLoschen(stDSLoschen);
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::BSTSucheAnfang(unsigned char ucTabelle)
{
  TryEnterCriticalSection(&vstTabellen[ucTabelle].csTabelle);
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::BSTSucheAnfang(STDSAndern& stDSAndern)
{
  EnterCriticalSection(&vstTabellen[stDSAndern.ucTabelle].csTabelle);
  FelderErstellen(stDSAndern);
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::BSTSucheAnfang(STDSEinfugen& stDSEinfugen)
{
  EnterCriticalSection(&vstTabellen[stDSEinfugen.ucTabelle].csTabelle);
  FelderErstellen(stDSEinfugen); stDSEinfugen.bGesperrt = true;
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::BSTSucheEnde(unsigned char ucTabelle)
{
  LeaveCriticalSection(&vstTabellen[ucTabelle].csTabelle);
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::BSTSucheEnde(STDSAndern& stDSAndern)
{
  LeaveCriticalSection(&vstTabellen[stDSAndern.ucTabelle].csTabelle);
  FelderLoschen(stDSAndern);
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::BSTSucheEnde(STDSEinfugen& stDSEinfugen)
{
  LeaveCriticalSection(&vstTabellen[stDSEinfugen.ucTabelle].csTabelle);
  FelderLoschen(stDSEinfugen);
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::AnderungFreigeben(unsigned char ucTabelle)
{
  LeaveCriticalSection(&vstTabellen[ucTabelle].csTabelle);
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::AnderungFreigeben(STDSAndern& stDSAndern)
{
  LeaveCriticalSection(&vstTabellen[stDSAndern.ucTabelle].csTabelle);
  FelderLoschen(stDSAndern);
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::AnderungFreigeben(STDSEinfugen& stDSEinfugen)
{
  LeaveCriticalSection(&vstTabellen[stDSEinfugen.ucTabelle].csTabelle);
  FelderLoschen(stDSEinfugen);
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::AnderungFreigeben(STDSLoschen& stDSLoschen)
{
  LeaveCriticalSection(&vstTabellen[stDSLoschen.ucTabelle].csTabelle);
  FelderLoschen(stDSLoschen);
}
//------------------------------------------------------------------------------------------------------------------------------------------
unsigned char* __vectorcall COBasisServer::TabStatusSpalten(unsigned char ucTabelle)
{
  return vstTabellen[ucTabelle].vucStatusSpalten;
}
//------------------------------------------------------------------------------------------------------------------------------------------
unsigned char __vectorcall COBasisServer::TabSpaltenAnzahl(unsigned char ucTabelle)
{
  return vstTabellen[ucTabelle].ucSpalten;
}
//------------------------------------------------------------------------------------------------------------------------------------------
unsigned long __vectorcall COBasisServer::TabDSAnzahl(unsigned char ucTabelle)
{
  return vstTabellen[ucTabelle].vlTabelle->Number();
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::CacheLoschen(bool bGesamt)
{
  void* pvDatenSatz; BYTE ucSpalte;
  for(BYTE ucTabelle = 0; ucTabelle < ucTabAnzahl; ucTabelle++){
    TryEnterCriticalSection(&vstTabellen[ucTabelle].csTabelle);
    pvDatenSatz = vstTabellen[ucTabelle].vlTabelle->IteratorToBegin();
    while(pvDatenSatz){
      EnterCriticalSection(&_Datensatz->csDatensatz);
      LeaveCriticalSection(&vstTabellen[ucTabelle].csTabelle);
      for(ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++){
        if(_Datensatz->vstDBFelder[ucSpalte].ucTTL > 0 && _Datensatz->vstDBFelder[ucSpalte].ucTTL < 0xFF){
          if(bGesamt){
            if(_Datensatz->vstDBFelder[ucSpalte].stFeld.vbWert){ VMFrei(vmDBFelder, _Datenfeld.vbWert); _Datenfeld.vbWert = NULL; }
          }
          else if(--_Datensatz->vstDBFelder[ucSpalte].ucTTL == 0){
            if(_Datenfeld.vbWert){ VMFrei(vmDBFelder, _Datenfeld.vbWert); _Datenfeld.vbWert = NULL; }
          }
        }
      }
      LeaveCriticalSection(&_Datensatz->csDatensatz);
      TryEnterCriticalSection(&vstTabellen[ucTabelle].csTabelle);
      vstTabellen[ucTabelle].vlTabelle->NextElement(pvDatenSatz);
    }
    LeaveCriticalSection(&vstTabellen[ucTabelle].csTabelle);
  }
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::DBStartOptimierung(COProtokollServer* pRePagServer)
{
  void* pvDatenSatz; VMBLOCK vbDatenDatei_Neu = nullptr, vbIndexDatei_Neu = nullptr, vbDatenDatei_Alt = nullptr; long lPosition;
	HANDLE hDatenDatei = NULL, hIndexDatei = NULL; LARGE_INTEGER liBytes_Datei; BYTE ucTabelle, ucTabEnde, ucSpalte, ucInfo = DB_KEINFEHLER;
  VMBLOCK vbDatei_Crypt; ULONG ulBytes_SumDaten, ulBytes_Daten, ulBytes_SumIndex, ulBytes_Index, ulDSNummer;

  if(pRePagServer){ 
		if(pRePagServer->Empfangen()){
			pRePagServer->Lese(&ucTabelle, BY_BYTE); ucTabEnde = ucTabelle + 1;
		}
	}
  else{ ucTabelle = 0; ucTabEnde = ucTabAnzahl; }

  for(; ucTabelle < ucTabEnde; ucTabelle++){
    EnterCriticalSection(&vstTabellen[ucTabelle].csTabelle);
    hDatenDatei = CreateFile(vstTabellen[ucTabelle].vbDateiName_dbd, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ, NULL, OPEN_EXISTING,
                             FILE_FLAG_OVERLAPPED | FILE_ATTRIBUTE_ARCHIVE | FILE_FLAG_WRITE_THROUGH, NULL);
    if(hDatenDatei == INVALID_HANDLE_VALUE){ LeaveCriticalSection(&vstTabellen[ucTabelle].csTabelle); ucInfo = DB_DATEIFEHLER; goto Ende; }

    if(!GetFileSizeEx(hDatenDatei, &liBytes_Datei)){ LeaveCriticalSection(&vstTabellen[ucTabelle].csTabelle); ucInfo = DB_DATEIFEHLER; goto Ende; }
				
		if(vstTabellen[ucTabelle].ucAttribute & AT_CRYPT){
			vbDatei_Crypt = VMBlock(liBytes_Datei.LowPart);
			if(!LeseDatei(hDatenDatei, vbDatei_Crypt, liBytes_Datei.LowPart, 0, ucInfo)){
				vbDatenDatei_Alt = nullptr;
				if(!DeCryptDatei(vbDatei_Crypt, vbDatenDatei_Alt, liBytes_Datei)){
					VMFrei(vbDatei_Crypt); if(vbDatenDatei_Alt) VMFrei(vbDatenDatei_Alt);
					LeaveCriticalSection(&vstTabellen[ucTabelle].csTabelle); ucInfo = DB_CRYPTFEHLER; goto Ende;
				}
			}
			else{ LeaveCriticalSection(&vstTabellen[ucTabelle].csTabelle); VMFrei(vbDatei_Crypt); ucInfo = DB_CRYPTFEHLER; goto Ende; }
		}
		else if(LeseDatei(hDatenDatei, vbDatenDatei_Alt, liBytes_Datei.LowPart, 0, ucInfo)){
			LeaveCriticalSection(&vstTabellen[ucTabelle].csTabelle); ucInfo = DB_DATEIFEHLER; goto Ende;
		}
		ulBytes_Daten = ulBytes_SumDaten = liBytes_Datei.LowPart;
		vbDatenDatei_Neu = VMBlock(liBytes_Datei.LowPart);

    hIndexDatei = CreateFile(vstTabellen[ucTabelle].vbDateiName_dbi, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ, NULL, OPEN_EXISTING,
                             FILE_FLAG_OVERLAPPED | FILE_ATTRIBUTE_ARCHIVE | FILE_FLAG_WRITE_THROUGH, NULL);
		if(hIndexDatei == INVALID_HANDLE_VALUE){ LeaveCriticalSection(&vstTabellen[ucTabelle].csTabelle); ucInfo = DB_DATEIFEHLER; goto Ende; }

    ulDSNummer = vstTabellen[ucTabelle].vlTabelle->Number();
    ulBytes_SumIndex = (ulDSNummer * vstTabellen[ucTabelle].ucSpalten * Adresse_32bit) + Adresse_32bit;
		vbIndexDatei_Neu = VMBlock(ulBytes_SumIndex);

		ulBytes_Index = ulBytes_SumIndex - Adresse_32bit;
    MemCopy(&vbIndexDatei_Neu[ulBytes_Index], &vplLetztePositionTab[ucTabelle], BY_LONG);
    lPosition = vplLetztePositionTab[ucTabelle];

    pvDatenSatz = vstTabellen[ucTabelle].vlTabelle->IteratorToBegin();
    while(pvDatenSatz){
      ucSpalte = vstTabellen[ucTabelle].ucSpalten;
      do{
        ucSpalte--;
        if(_Datenfeld.ulLange){
					ulBytes_Daten -= _Datenfeld.ulLange;
					if(_Datenfeld.vbWert) MemCopy(&vbDatenDatei_Neu[ulBytes_Daten], _Datenfeld.vbWert, _Datenfeld.ulLange);
					else MemCopy(&vbDatenDatei_Neu[ulBytes_Daten], &vbDatenDatei_Alt[_Datensatz->vstDBFelder[ucSpalte].lPosition], _Datenfeld.ulLange);
          lPosition -= _Datenfeld.ulLange;
        }
				ulBytes_Index -= BY_LONG;
        _Datensatz->vstDBFelder[ucSpalte].lPosition = lPosition;
        MemCopy(&vbIndexDatei_Neu[ulBytes_Index], &lPosition, BY_LONG);
      }
      while(ucSpalte);
      _Datensatz->ulNummer = ulDSNummer--;
      vstTabellen[ucTabelle].vlTabelle->NextElement(pvDatenSatz);
    }

    CopyFile(vstTabellen[ucTabelle].vbDateiName_dbd, vstTabellen[ucTabelle].vbDateiName_tmd, false);

    if(vstTabellen[ucTabelle].ucAttribute & AT_CRYPT){
      vbDatei_Crypt = NULL; liBytes_Datei.LowPart = ulBytes_SumDaten;
      if(!EnCryptDatei(vbDatenDatei_Neu, vbDatei_Crypt, liBytes_Datei)){
				VMFrei(vbDatenDatei_Neu); if(vbDatei_Crypt) VMFrei(vbDatei_Crypt);
				LeaveCriticalSection(&vstTabellen[ucTabelle].csTabelle); ucInfo = DB_CRYPTFEHLER; goto Ende;
      }
			else{
				SchreibeDatei(hDatenDatei, vbDatei_Crypt, liBytes_Datei.LowPart, 0, ucInfo);
				VMFrei(vbDatei_Crypt); vbDatei_Crypt = nullptr;
			}
    }
		else SchreibeDatei(hDatenDatei, vbDatenDatei_Neu, ulBytes_SumDaten, 0, ucInfo);
    CloseHandle(hDatenDatei); hDatenDatei = NULL; VMFrei(vbDatenDatei_Neu); vbDatenDatei_Neu = NULL;

    if(ucInfo){	
			CopyFile(vstTabellen[ucTabelle].vbDateiName_tmd, vstTabellen[ucTabelle].vbDateiName_dbd, false);
			LeaveCriticalSection(&vstTabellen[ucTabelle].csTabelle); goto Ende;
		}

    CopyFile(vstTabellen[ucTabelle].vbDateiName_dbi, vstTabellen[ucTabelle].vbDateiName_tmi, false);

    if(vstTabellen[ucTabelle].ucAttribute & AT_CRYPT){
      vbDatei_Crypt = NULL; liBytes_Datei.LowPart = ulBytes_SumIndex;
      if(!EnCryptDatei(vbIndexDatei_Neu, vbDatei_Crypt, liBytes_Datei)){
        VMFrei(vbIndexDatei_Neu); if(vbDatei_Crypt) VMFrei(vbDatei_Crypt);
				LeaveCriticalSection(&vstTabellen[ucTabelle].csTabelle); ucInfo = DB_CRYPTFEHLER; goto Ende;
      }
			else{
				SchreibeDatei(hIndexDatei, vbDatei_Crypt, liBytes_Datei.LowPart, 0, ucInfo);
				VMFrei(vbDatei_Crypt); vbDatei_Crypt = NULL;
			}
    }
		else SchreibeDatei(hIndexDatei, vbIndexDatei_Neu, ulBytes_SumIndex, 0, ucInfo);
    CloseHandle(hIndexDatei); hIndexDatei = NULL; VMFrei(vbIndexDatei_Neu); vbIndexDatei_Neu = NULL;

    if(ucInfo){
      CopyFile(vstTabellen[ucTabelle].vbDateiName_tmi, vstTabellen[ucTabelle].vbDateiName_dbi, false);
      CopyFile(vstTabellen[ucTabelle].vbDateiName_tmd, vstTabellen[ucTabelle].vbDateiName_dbd, false);
			LeaveCriticalSection(&vstTabellen[ucTabelle].csTabelle); goto Ende;
    }
    VMFrei(vbIndexDatei_Neu); vbIndexDatei_Neu = NULL;
    DeleteFile(vstTabellen[ucTabelle].vbDateiName_tmd);
    DeleteFile(vstTabellen[ucTabelle].vbDateiName_tmi);

    if(vbDatenDatei_Neu){ VMFrei(vbDatenDatei_Neu); vbDatenDatei_Neu = NULL; }
    if(hDatenDatei){ CloseHandle(hDatenDatei); hDatenDatei = NULL; }
    if(vbIndexDatei_Neu){ VMFrei(vbIndexDatei_Neu); vbIndexDatei_Neu = NULL; }
    if(hIndexDatei){ CloseHandle(hIndexDatei); hIndexDatei = NULL; }
    LeaveCriticalSection(&vstTabellen[ucTabelle].csTabelle);
  }

Ende:
	if(vbDatenDatei_Neu){ VMFrei(vbDatenDatei_Neu); vbDatenDatei_Neu = NULL; }
	if(hDatenDatei){ CloseHandle(hDatenDatei); hDatenDatei = NULL; }
	if(vbIndexDatei_Neu){ VMFrei(vbIndexDatei_Neu); vbIndexDatei_Neu = NULL; }
	if(hIndexDatei){ CloseHandle(hIndexDatei); hIndexDatei = NULL; }

  if(pRePagServer){
		pRePagServer->ucInfo = ucInfo;
    if(!pRePagServer->ucInfo) pRePagServer->SendeOK();
		pRePagServer->Senden();
  }
}
//------------------------------------------------------------------------------------------------------------------------------------------
BYTE __vectorcall COBasisServer::BSTSuche(_In_ BYTE ucTabelle, _In_ BYTE ucWurzel, _Out_ void*& pvDatenSatz, _In_ void* pvDaten, _Out_ BYTE& ucInfo)
{
  STFeld stSuchFeld;
  ErstelleDatenFelder(vstTabellen[ucTabelle].vucStatusSpalten[BSTSpalte(ucTabelle, ucWurzel)], stSuchFeld.ulLange, stSuchFeld.vbWert);
  MemCopy(stSuchFeld.vbWert, pvDaten, stSuchFeld.ulLange);
  if(vstTabellen[ucTabelle].vlTabelle->Number() > 3){
    pvDatenSatz = BSTSuche(ucTabelle, BSTSpalte(ucTabelle, ucWurzel), vstTabellen[ucTabelle].vpstWurzel[ucWurzel], stSuchFeld);
    VMFrei(stSuchFeld.vbWert); if(pvDatenSatz) return ucInfo = DB_KEINFEHLER;
  }
  else{
    BYTE ucBSTSpalte = BSTSpalte(ucTabelle, ucWurzel);
    pvDatenSatz = vstTabellen[ucTabelle].vlTabelle->IteratorToBegin();
    while(pvDatenSatz){
      switch(FeldTyp(vstTabellen[ucTabelle].vucStatusSpalten[ucBSTSpalte])){
        case FT_BOOL:
					if(*(PCHAR)((STDBSatz*)vstTabellen[ucTabelle].vlTabelle->Element(pvDatenSatz))->vstDBFelder[ucBSTSpalte].stFeld.vbWert
						 == *(PCHAR)stSuchFeld.vbWert){ VMFrei(stSuchFeld.vbWert); return ucInfo = DB_KEINFEHLER;	}
          break;
        case FT_CHAR:
					if(*(PCHAR)((STDBSatz*)vstTabellen[ucTabelle].vlTabelle->Element(pvDatenSatz))->vstDBFelder[ucBSTSpalte].stFeld.vbWert
            == *(PCHAR)stSuchFeld.vbWert){ VMFrei(stSuchFeld.vbWert); return ucInfo = DB_KEINFEHLER; }
          break;
        case FT_BYTE:
					if(*(PBYTE)((STDBSatz*)vstTabellen[ucTabelle].vlTabelle->Element(pvDatenSatz))->vstDBFelder[ucBSTSpalte].stFeld.vbWert
             == *(PBYTE)stSuchFeld.vbWert){ VMFrei(stSuchFeld.vbWert); return ucInfo = DB_KEINFEHLER; }
          break;
        case FT_SHORT:
					if(*(PSHORT)((STDBSatz*)vstTabellen[ucTabelle].vlTabelle->Element(pvDatenSatz))->vstDBFelder[ucBSTSpalte].stFeld.vbWert
             == *(PSHORT)stSuchFeld.vbWert){ VMFrei(stSuchFeld.vbWert); return ucInfo = DB_KEINFEHLER; }
          break;
        case FT_USHORT:
					if(*(PUSHORT)((STDBSatz*)vstTabellen[ucTabelle].vlTabelle->Element(pvDatenSatz))->vstDBFelder[ucBSTSpalte].stFeld.vbWert
             == *(PUSHORT)stSuchFeld.vbWert){ VMFrei(stSuchFeld.vbWert); return ucInfo = DB_KEINFEHLER;	}
          break;
        case FT_LONG:
					if(*(PLONG)((STDBSatz*)vstTabellen[ucTabelle].vlTabelle->Element(pvDatenSatz))->vstDBFelder[ucBSTSpalte].stFeld.vbWert
             == *(PLONG)stSuchFeld.vbWert){ VMFrei(stSuchFeld.vbWert); return ucInfo = DB_KEINFEHLER;	}
          break;
        case FT_ULONG:
					if(*(PULONG)((STDBSatz*)vstTabellen[ucTabelle].vlTabelle->Element(pvDatenSatz))->vstDBFelder[ucBSTSpalte].stFeld.vbWert
             == *(PULONG)stSuchFeld.vbWert){ VMFrei(stSuchFeld.vbWert); return ucInfo = DB_KEINFEHLER; }
          break;
        case FT_LONGLONG:
					if(*(long long*)((STDBSatz*)vstTabellen[ucTabelle].vlTabelle->Element(pvDatenSatz))->vstDBFelder[ucBSTSpalte].stFeld.vbWert
             == *(long long*)stSuchFeld.vbWert){ VMFrei(stSuchFeld.vbWert); return ucInfo = DB_KEINFEHLER; }
          break;
        case FT_FLOAT:
					if(*(float*)((STDBSatz*)vstTabellen[ucTabelle].vlTabelle->Element(pvDatenSatz))->vstDBFelder[ucBSTSpalte].stFeld.vbWert
             == *(float*)stSuchFeld.vbWert){ VMFrei(stSuchFeld.vbWert); return ucInfo = DB_KEINFEHLER; }
          break;
        case FT_DOUBLE:
					if(*(double*)((STDBSatz*)vstTabellen[ucTabelle].vlTabelle->Element(pvDatenSatz))->vstDBFelder[ucBSTSpalte].stFeld.vbWert
             == *(double*)stSuchFeld.vbWert){ VMFrei(stSuchFeld.vbWert); return ucInfo = DB_KEINFEHLER;	}
          break;
        case FT_COMMA4:
					if(!Komma4Vergleich(((STDBSatz*)vstTabellen[ucTabelle].vlTabelle->Element(pvDatenSatz))->vstDBFelder[ucBSTSpalte].stFeld.vbWert,
															stSuchFeld.vbWert)){ VMFrei(stSuchFeld.vbWert); return ucInfo = DB_KEINFEHLER; }
        case FT_COMMA4_80:
					if(!Komma4_80Vergleich(((STDBSatz*)vstTabellen[ucTabelle].vlTabelle->Element(pvDatenSatz))->vstDBFelder[ucBSTSpalte].stFeld.vbWert,
																 stSuchFeld.vbWert)){ VMFrei(stSuchFeld.vbWert); return ucInfo = DB_KEINFEHLER;	}
        case FT_DATE:
        case FT_TIME:
					if(!ZeitVergleich(((STDBSatz*)vstTabellen[ucTabelle].vlTabelle->Element(pvDatenSatz))->vstDBFelder[ucBSTSpalte].stFeld.vbWert,
														stSuchFeld.vbWert)){ VMFrei(stSuchFeld.vbWert); return ucInfo = DB_KEINFEHLER; }
				case FT_BIT128:
					if(!BIT128Compare(*(BIT128*)((STDBSatz*)vstTabellen[ucTabelle].vlTabelle->Element(pvDatenSatz))->vstDBFelder[ucBSTSpalte].stFeld.vbWert,
															*(BIT128*)stSuchFeld.vbWert)){ VMFrei(stSuchFeld.vbWert); return ucInfo = DB_KEINFEHLER; }
      }
      vstTabellen[ucTabelle].vlTabelle->NextElement(pvDatenSatz);
    }
  }
  VMFrei(stSuchFeld.vbWert);
  return ucInfo = DB_KEINEDATEN;;
}
//------------------------------------------------------------------------------------------------------------------------------------------
BYTE __vectorcall COBasisServer::BSTSuche(_In_ STDSAndern& stDSAndern, _In_ BYTE ucWurzel, _In_ void* pvDaten, _Out_ BYTE& ucInfo)
{
	if(!BSTSuche(stDSAndern.ucTabelle, ucWurzel, stDSAndern.pvDatenSatz, pvDaten, ucInfo)) return DSAlteFeldWerte(stDSAndern, ucInfo);
	else ucInfo = DB_KEINEDATEN;
	return ucInfo;
}
//------------------------------------------------------------------------------------------------------------------------------------------
BYTE __vectorcall COBasisServer::BSTSuche(_In_ STDSAndern& stDSAndern, _In_ BYTE ucWurzel, _In_ COStringA* pasString, _Out_ BYTE& ucInfo)
{
	if(!BSTSuche(stDSAndern.ucTabelle, ucWurzel, stDSAndern.pvDatenSatz, pasString, ucInfo)) return DSAlteFeldWerte(stDSAndern, ucInfo);
	else ucInfo = DB_KEINEDATEN;
	return ucInfo;
}
//------------------------------------------------------------------------------------------------------------------------------------------
BYTE __vectorcall COBasisServer::BSTSuche(_In_ BYTE ucTabelle, _In_ BYTE ucWurzel, _Out_ void*& pvDatenSatz, _In_ COStringA* pasString, _Out_ BYTE& ucInfo)
{
  STFeld stSuchFeld;
  stSuchFeld.ulLange = pasString->Length(); stSuchFeld.vbWert = VMBlock(stSuchFeld.ulLange);
  MemCopy(stSuchFeld.vbWert, pasString->c_Str(), stSuchFeld.ulLange);
  if(vstTabellen[ucTabelle].vlTabelle->Number() > 3){
    pvDatenSatz = BSTSuche(ucTabelle, BSTSpalte(ucTabelle, ucWurzel), vstTabellen[ucTabelle].vpstWurzel[ucWurzel], stSuchFeld);
    VMFrei(stSuchFeld.vbWert); if(pvDatenSatz) return ucInfo = DB_KEINFEHLER;
  }
  else{
    BYTE ucBSTSpalte = BSTSpalte(ucTabelle, ucWurzel);
    pvDatenSatz = vstTabellen[ucTabelle].vlTabelle->IteratorToBegin();
    while(pvDatenSatz){
      if(!StrCompare(((STDBSatz*)vstTabellen[ucTabelle].vlTabelle->Element(pvDatenSatz))->vstDBFelder[ucBSTSpalte].stFeld.vbWert,
        ((STDBSatz*)vstTabellen[ucTabelle].vlTabelle->Element(pvDatenSatz))->vstDBFelder[ucBSTSpalte].stFeld.ulLange, stSuchFeld.vbWert, stSuchFeld.ulLange)){
        VMFrei(stSuchFeld.vbWert); if(pvDatenSatz) return ucInfo = DB_KEINFEHLER;
      }
      vstTabellen[ucTabelle].vlTabelle->NextElement(pvDatenSatz);
    }
  }
  VMFrei(stSuchFeld.vbWert);
  return ucInfo = DB_KEINEDATEN;
}
//------------------------------------------------------------------------------------------------------------------------------------------
void* __vectorcall COBasisServer::BSTSuche(unsigned char ucTabelle, unsigned char ucBSTSpalte, STBaumKnoten* pstKnoten, STFeld& stSuchFeld)
{
  if(!pstKnoten) return nullptr;
  TryEnterCriticalSection(&((STDBSatz*)vstTabellen[ucTabelle].vlTabelle->Element(pstKnoten->pvDatenSatz))->csDatensatz);
  char cVergleich = FeldVergleich(vstTabellen[ucTabelle].vucStatusSpalten[ucBSTSpalte], stSuchFeld,
    ((STDBSatz*)vstTabellen[ucTabelle].vlTabelle->Element(pstKnoten->pvDatenSatz))->vstDBFelder[ucBSTSpalte].stFeld);
  LeaveCriticalSection(&((STDBSatz*)vstTabellen[ucTabelle].vlTabelle->Element(pstKnoten->pvDatenSatz))->csDatensatz);
  if(!cVergleich) return pstKnoten->pvDatenSatz;
  if(cVergleich < 0) return BSTSuche(ucTabelle, ucBSTSpalte, pstKnoten->pstLinks, stSuchFeld);
  else return BSTSuche(ucTabelle, ucBSTSpalte, pstKnoten->pstRechts, stSuchFeld);
}
//------------------------------------------------------------------------------------------------------------------------------------------
void* __vectorcall COBasisServer::BSTSuchEinfugen(BYTE ucTabelle, BYTE ucBSTSpalte, STBaumKnoten* pstKnoten, STFeld& stSuchFeld)
{
  if(!pstKnoten) return nullptr;
  char cVergleich = FeldVergleich(vstTabellen[ucTabelle].vucStatusSpalten[ucBSTSpalte], stSuchFeld,
		((STDBSatz*)vstTabellen[ucTabelle].vlTabelle->Element(pstKnoten->pvDatenSatz))->vstDBFelder[ucBSTSpalte].stFeld);
  if(!cVergleich) return pstKnoten;
  if(cVergleich < 0) return BSTSuchEinfugen(ucTabelle, ucBSTSpalte, pstKnoten->pstLinks, stSuchFeld);
  else return BSTSuchEinfugen(ucTabelle, ucBSTSpalte, pstKnoten->pstRechts, stSuchFeld);
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::BSTEntfernen(BYTE ucTabelle, STBaumKnoten*& vpstKnoten)
{
  if(!vpstKnoten) return;
  BSTEntfernen(ucTabelle, vpstKnoten->pstLinks);
  BSTEntfernen(ucTabelle, vpstKnoten->pstRechts);
  VMFreiS(vmDBFelder, vpstKnoten);
}
//------------------------------------------------------------------------------------------------------------------------------------------
bool __vectorcall COBasisServer::BSTSuchLoschen(BYTE ucTabelle, BYTE ucBSTSpalte, STBaumKnoten*& pstVorherigerKt, STBaumKnoten* pstKnoten, char& cKnoten, STFeld& stSuchFeld)
{
  if(vstTabellen[ucTabelle].vlTabelle->Number() > 3){
    if(!pstKnoten) return false;
    char cVergleich = FeldVergleich(vstTabellen[ucTabelle].vucStatusSpalten[ucBSTSpalte], stSuchFeld,
			((STDBSatz*)vstTabellen[ucTabelle].vlTabelle->Element(pstKnoten->pvDatenSatz))->vstDBFelder[ucBSTSpalte].stFeld);
    if(!cVergleich) return true;
    pstVorherigerKt = pstKnoten; cKnoten = cVergleich;
    if(cVergleich < 0) return BSTSuchLoschen(ucTabelle, ucBSTSpalte, pstVorherigerKt, pstKnoten->pstLinks, cKnoten, stSuchFeld);
    else return BSTSuchLoschen(ucTabelle, ucBSTSpalte, pstVorherigerKt, pstKnoten->pstRechts, cKnoten, stSuchFeld);
  }
  return false;
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::BSTLoschen(BYTE ucTabelle, BYTE ucWurzel, STBaumKnoten* pstVorherigerKt, char& cKnoten)
{
  STBaumKnoten* vpstLoschKt; STBaumKnoten* stKnoten;
  if(!cKnoten){
    vpstLoschKt = vstTabellen[ucTabelle].vpstWurzel[ucWurzel];
    stKnoten = vstTabellen[ucTabelle].vpstWurzel[ucWurzel]->pstRechts;
    vstTabellen[ucTabelle].vpstWurzel[ucWurzel] = stKnoten;
  }
  else if(cKnoten < 0){
    vpstLoschKt = pstVorherigerKt->pstLinks;
    pstVorherigerKt->pstLinks = vpstLoschKt->pstRechts;
    stKnoten = pstVorherigerKt->pstLinks;
  }
  else{
    vpstLoschKt = pstVorherigerKt->pstRechts;
    pstVorherigerKt->pstRechts = vpstLoschKt->pstRechts;
    stKnoten = pstVorherigerKt->pstRechts;
  }

  if(stKnoten){
    while(stKnoten->pstLinks) stKnoten = stKnoten->pstLinks;
    stKnoten->pstLinks = vpstLoschKt->pstLinks;
  }
  VMFreiS(vmDBFelder, vpstLoschKt);
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::BSTAnfugen(BYTE ucTabelle, BYTE ucBSTSpalte, STBaumKnoten*& vpstKnoten, void* pvDatenSatz)
{
  if(!vpstKnoten){
    vpstKnoten = (STBaumKnoten*)VMBlock(vmDBFelder, BY_STBaumKnoten);
    vpstKnoten->pstLinks = 0;
    vpstKnoten->pstRechts = 0;
    vpstKnoten->pvDatenSatz = pvDatenSatz;
    return;
  }
  if(FeldVergleich(vstTabellen[ucTabelle].vucStatusSpalten[ucBSTSpalte],
		((STDBSatz*)vstTabellen[ucTabelle].vlTabelle->Element(pvDatenSatz))->vstDBFelder[ucBSTSpalte].stFeld,
									 ((STDBSatz*)vstTabellen[ucTabelle].vlTabelle->Element(vpstKnoten->pvDatenSatz))->vstDBFelder[ucBSTSpalte].stFeld) < 0)
    BSTAnfugen(ucTabelle, ucBSTSpalte, vpstKnoten->pstLinks, pvDatenSatz);
  else BSTAnfugen(ucTabelle, ucBSTSpalte, vpstKnoten->pstRechts, pvDatenSatz);
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::BSTAnfugenS(BYTE ucTabelle, BYTE ucBSTSpalte, STBaumKnoten*& vpstKnoten, void* pvDatenSatz)
{
  if(!vpstKnoten){
    vpstKnoten = (STBaumKnoten*)VMBlockS(vmDBFelder, BY_STBaumKnoten);
    vpstKnoten->pstLinks = 0;
    vpstKnoten->pstRechts = 0;
    vpstKnoten->pvDatenSatz = pvDatenSatz;
    return;
  }
  if(FeldVergleich(vstTabellen[ucTabelle].vucStatusSpalten[ucBSTSpalte],
    ((STDBSatz*)vstTabellen[ucTabelle].vlTabelle->Element(pvDatenSatz))->vstDBFelder[ucBSTSpalte].stFeld,
									 ((STDBSatz*)vstTabellen[ucTabelle].vlTabelle->Element(vpstKnoten->pvDatenSatz))->vstDBFelder[ucBSTSpalte].stFeld) < 0)
    BSTAnfugenS(ucTabelle, ucBSTSpalte, vpstKnoten->pstLinks, pvDatenSatz);
  else BSTAnfugenS(ucTabelle, ucBSTSpalte, vpstKnoten->pstRechts, pvDatenSatz);
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::BSTAusgleichen(BYTE ucTabelle, BYTE ucWurzel)
{
#ifndef _64bit
  void** vppvDatenSatze = (void**)VMBlock(4 * vstTabellen[ucTabelle].vlTabelle->Number());
#else
	void** vppvDatenSatze = (void**)VMBlock(8 * vstTabellen[ucTabelle].vlTabelle->Number());
#endif
  if(!vppvDatenSatze) return;
  void* pvDatenSatz = vstTabellen[ucTabelle].vlTabelle->IteratorToBegin(); void* pvVorherigerDS = nullptr; ULONG ulDatenSatz = 0;
  vppvDatenSatze[ulDatenSatz++] = pvDatenSatz;
  vstTabellen[ucTabelle].vlTabelle->NextElement(pvDatenSatz, pvVorherigerDS);

  BYTE ucBSTSpalte = BSTSpalte(ucTabelle, ucWurzel);
  while(pvDatenSatz){
    if(FeldVergleich(vstTabellen[ucTabelle].vucStatusSpalten[ucBSTSpalte],
      ((STDBSatz*)vstTabellen[ucTabelle].vlTabelle->Element(pvDatenSatz))->vstDBFelder[ucBSTSpalte].stFeld,
                     ((STDBSatz*)vstTabellen[ucTabelle].vlTabelle->Element(pvVorherigerDS))->vstDBFelder[ucBSTSpalte].stFeld) != 0)
      vppvDatenSatze[ulDatenSatz++] = pvDatenSatz;
    vstTabellen[ucTabelle].vlTabelle->NextElement(pvDatenSatz, pvVorherigerDS);
  }

  switch(ulDatenSatz){
    case 0:  break;
    case 1:	 BSTAnfugenS(ucTabelle, ucBSTSpalte, vstTabellen[ucTabelle].vpstWurzel[ucWurzel], vppvDatenSatze[0]);
					   vppvDatenSatze[0] = NULL; break;
    case 2:	 BSTAnfugenS(ucTabelle, ucBSTSpalte, vstTabellen[ucTabelle].vpstWurzel[ucWurzel], vppvDatenSatze[1]);
						 vppvDatenSatze[1] = NULL; break;
    case 3:	 BSTAnfugenS(ucTabelle, ucBSTSpalte, vstTabellen[ucTabelle].vpstWurzel[ucWurzel], vppvDatenSatze[1]);
						 vppvDatenSatze[1] = NULL; break;
    default: BSTAnfugenS(ucTabelle, ucBSTSpalte, vstTabellen[ucTabelle].vpstWurzel[ucWurzel], vppvDatenSatze[ulDatenSatz / 2]);
						 vppvDatenSatze[ulDatenSatz / 2] = NULL;
						 BSTKonstruktion(ucTabelle, ucBSTSpalte, vstTabellen[ucTabelle].vpstWurzel[ucWurzel], vppvDatenSatze, ulDatenSatz / 2);
  }

  for(ULONG ulx = 0; ulx < ulDatenSatz; ulx++){
    if(vppvDatenSatze[ulx]) BSTAnfugenS(ucTabelle, ucBSTSpalte, vstTabellen[ucTabelle].vpstWurzel[ucWurzel], vppvDatenSatze[ulx]);
  }
  VMFrei(vppvDatenSatze);
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::BSTKonstruktion(BYTE ucTabelle, BYTE ucBSTSpalte, STBaumKnoten*& pstKnoten, void** ppvDatenSatze, ULONG ulDatenSatz)
{
  COList* vlEbene = COListV(false);

  ULONG ulBaum = ulDatenSatz / 2;
  VMBLOCK vbBaum = VMBlock(BY_ULONG);
  MemCopy(vbBaum, &ulBaum, BY_ULONG);
  vlEbene->ToEndS(vbBaum);

  vbBaum = VMBlock(BY_ULONG);
  ulBaum += ulDatenSatz;
  MemCopy(vbBaum, &ulBaum, BY_ULONG);
  vlEbene->ToEndS(vbBaum);

  void* pvBaum = vlEbene->IteratorToBegin(); ULONG ulBaumHalbe = 0; ULONG ulBaumRechts = ulBaum; ULONG ulBaumLinks = 0;
  while(pvBaum){
    ulBaumLinks = *(PULONG)vlEbene->Element(pvBaum);
    if(ulBaumLinks < ulBaumRechts) ulBaumHalbe = ulBaumLinks / 2;
    BSTAnfugenS(ucTabelle, ucBSTSpalte, pstKnoten, ppvDatenSatze[ulBaumLinks]); ppvDatenSatze[ulBaumLinks] = NULL;
    vlEbene->DeleteFirstElement(pvBaum, true);
    if(ulBaumHalbe){
      if(ulBaumLinks < ulBaumRechts) ulBaum = ulBaumHalbe;
      else ulBaum = ulBaumLinks - ulBaumHalbe;
      vbBaum = VMBlockS(BY_ULONG); MemCopy(vbBaum, &ulBaum, BY_ULONG); vlEbene->ToEndS(vbBaum);
      ulBaum = ulBaumLinks + ulBaumHalbe;
      vbBaum = VMBlockS(BY_ULONG); MemCopy(vbBaum, &ulBaum, BY_ULONG); vlEbene->ToEndS(vbBaum);
    }

    ulBaumRechts = *(PULONG)vlEbene->Element(pvBaum);
    BSTAnfugenS(ucTabelle, ucBSTSpalte, pstKnoten, ppvDatenSatze[ulBaumRechts]); ppvDatenSatze[ulBaumRechts] = NULL;
    vlEbene->DeleteFirstElement(pvBaum, true);

    if(ulBaumHalbe){
      ulBaum = ulBaumRechts - ulBaumHalbe;
      vbBaum = VMBlockS(BY_ULONG); MemCopy(vbBaum, &ulBaum, BY_ULONG); vlEbene->ToEndS(vbBaum);
      ulBaum = ulBaumRechts + ulBaumHalbe;
      vbBaum = VMBlockS(BY_ULONG); MemCopy(vbBaum, &ulBaum, BY_ULONG); vlEbene->ToEndS(vbBaum);
    }
  }
  VMFreiV(vlEbene);
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::DBAusgleichen(COProtokollServer* pRePagServer)
{
	BYTE ucTabelle, ucTabEnde;
	if(pRePagServer){
		if(pRePagServer->Empfangen()){ pRePagServer->Lese(&ucTabelle, BY_BYTE); ucTabEnde = ucTabelle + 1; }
	}
	else{ ucTabelle = 0; ucTabEnde = ucTabAnzahl; }

	for(; ucTabelle < ucTabEnde; ucTabelle++){
		EnterCriticalSection(&vstTabellen[ucTabelle].csTabelle);
		for(BYTE ucWurzel = 0; ucWurzel < vstTabellen[ucTabelle].ucWurzeln; ucWurzel++){
			BSTEntfernen(ucTabelle, vstTabellen[ucTabelle].vpstWurzel[ucWurzel]);
			vstTabellen[ucTabelle].vpstWurzel[ucWurzel] = nullptr;
			BSTAusgleichen(ucTabelle, ucWurzel);
		}
		LeaveCriticalSection(&vstTabellen[ucTabelle].csTabelle);
	}

	if(pRePagServer){
		if(!pRePagServer->ucInfo) pRePagServer->SendeOK();
		pRePagServer->Senden();
  }
}
//------------------------------------------------------------------------------------------------------------------------------------------
unsigned char __vectorcall COBasisServer::BSTSpalte(unsigned char& ucTabelle, unsigned char ucWurzel)
{
  BYTE ucBaum = 0;
  for(BYTE ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++){
    if(vstTabellen[ucTabelle].vucStatusSpalten[ucSpalte] & FT_KEY){
      if(ucBaum == ucWurzel) return ucSpalte;
      ucBaum++;
    }
  }
  return NULL;
}
//------------------------------------------------------------------------------------------------------------------------------------------