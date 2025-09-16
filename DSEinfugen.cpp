/******************************************************************************
MIT License

Copyright(c) 2025 René Pagel

Filename: DSEinfugen.cpp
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
#include "Datenbank.h"
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::DBDatenSatzEinfugen(COProtokollServer* pRePagServer)
{
  if(pRePagServer->Empfangen()){
    if(!DatenSatzEinfugen(pRePagServer)) pRePagServer->SendeOK();
  }
	pRePagServer->Senden();
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::DBDatenSatzMaxEinfugen(COProtokollServer* pRePagServer)
{
  if(pRePagServer->Empfangen()){
    STFeld stMaxFeld;
    if(!DatenSatzMaxEinfugen(pRePagServer, stMaxFeld)){
			pRePagServer->NeueSendung();
			pRePagServer->Schreibe(&stMaxFeld.ulLange, BY_ULONG);
			pRePagServer->Schreibe(stMaxFeld.vbWert, stMaxFeld.ulLange);
      VMFrei(vmServer, stMaxFeld.vbWert);
    }
  }
	pRePagServer->Senden();
}
//------------------------------------------------------------------------------------------------------------------------------------------
unsigned char __vectorcall COBasisServer::DatenSatzEinfugen(COProtokoll* pProtokoll)
{
  STDSEinfugen stDSEinfugen; BYTE ucSpalte;
  pProtokoll->Lese(&stDSEinfugen.ucBackup, BY_BYTE);
  pProtokoll->Lese(&stDSEinfugen.ucTabelle, BY_BYTE);
  stDSEinfugen.ulBytes = 2; stDSEinfugen.bGesperrt = false;
  stDSEinfugen.vpstFelder = (STFeld*)VMBlock(BY_STFeld * vstTabellen[stDSEinfugen.ucTabelle].ucSpalten);
  for(ucSpalte = 0; ucSpalte < vstTabellen[stDSEinfugen.ucTabelle].ucSpalten; ucSpalte++)
    ErstelleDatenFelder(vstTabellen[stDSEinfugen.ucTabelle].vucStatusSpalten[ucSpalte], stDSEinfugen.vpstFelder[ucSpalte].ulLange, stDSEinfugen.vpstFelder[ucSpalte].vbWert);

  for(ucSpalte = 0; ucSpalte < vstTabellen[stDSEinfugen.ucTabelle].ucSpalten; ucSpalte++){
    switch(FeldTyp(vstTabellen[stDSEinfugen.ucTabelle].vucStatusSpalten[ucSpalte])){
      case FT_SHORTSTR:
				pProtokoll->Lese(&stDSEinfugen.vpstFelder[ucSpalte].ulLange, BY_BYTE); stDSEinfugen.ulBytes++;
        if(stDSEinfugen.vpstFelder[ucSpalte].ulLange){
          stDSEinfugen.vpstFelder[ucSpalte].vbWert = VMBlock(stDSEinfugen.vpstFelder[ucSpalte].ulLange);
          pProtokoll->Lese(stDSEinfugen.vpstFelder[ucSpalte].vbWert, stDSEinfugen.vpstFelder[ucSpalte].ulLange);
          stDSEinfugen.ulBytes += stDSEinfugen.vpstFelder[ucSpalte].ulLange;
        }	break;
      case FT_MEMOSTR:
				pProtokoll->Lese(&stDSEinfugen.vpstFelder[ucSpalte].ulLange, BY_USHORT); stDSEinfugen.ulBytes += BY_USHORT;
        if(stDSEinfugen.vpstFelder[ucSpalte].ulLange){
          stDSEinfugen.vpstFelder[ucSpalte].vbWert = VMBlock(stDSEinfugen.vpstFelder[ucSpalte].ulLange);
          pProtokoll->Lese(stDSEinfugen.vpstFelder[ucSpalte].vbWert, stDSEinfugen.vpstFelder[ucSpalte].ulLange);
          stDSEinfugen.ulBytes += stDSEinfugen.vpstFelder[ucSpalte].ulLange;
        }	break;
      case FT_SMALLIMAGE:
				pProtokoll->Lese(&stDSEinfugen.vpstFelder[ucSpalte].ulLange, BY_USHORT); stDSEinfugen.ulBytes += BY_USHORT;
        if(stDSEinfugen.vpstFelder[ucSpalte].ulLange){
          stDSEinfugen.vpstFelder[ucSpalte].vbWert = VMBlock(stDSEinfugen.vpstFelder[ucSpalte].ulLange);
          pProtokoll->Lese(stDSEinfugen.vpstFelder[ucSpalte].vbWert, stDSEinfugen.vpstFelder[ucSpalte].ulLange);
          stDSEinfugen.ulBytes += stDSEinfugen.vpstFelder[ucSpalte].ulLange + 23;
        }	break;
      case FT_VIDEO:
      case FT_AUDIO:
      case FT_DOCUMENT:
      case FT_BIGIMAGE:
      case FT_LONGSTR:
				pProtokoll->Lese(&stDSEinfugen.vpstFelder[ucSpalte].ulLange, BY_ULONG); stDSEinfugen.ulBytes += BY_ULONG;
        if(stDSEinfugen.vpstFelder[ucSpalte].ulLange){
          stDSEinfugen.vpstFelder[ucSpalte].vbWert = VMBlock(stDSEinfugen.vpstFelder[ucSpalte].ulLange);
          pProtokoll->Lese(stDSEinfugen.vpstFelder[ucSpalte].vbWert, stDSEinfugen.vpstFelder[ucSpalte].ulLange);
          stDSEinfugen.ulBytes += stDSEinfugen.vpstFelder[ucSpalte].ulLange + 25;
        }	break;
      default:
				pProtokoll->Lese(stDSEinfugen.vpstFelder[ucSpalte].vbWert, stDSEinfugen.vpstFelder[ucSpalte].ulLange);
        stDSEinfugen.ulBytes += stDSEinfugen.vpstFelder[ucSpalte].ulLange;
    }
  }

  if(TabelleAndern(stDSEinfugen, ((COProtokollServer*)pProtokoll)->ucInfo)) FehlerEintrag(pBasisServer->asName, "DBEngine_DatenSatzEinfugen", pProtokoll->ucInfo);
  AnderungFreigeben(stDSEinfugen); return pProtokoll->ucInfo;
}
//------------------------------------------------------------------------------------------------------------------------------------------
unsigned char __vectorcall COBasisServer::DatenSatzMaxEinfugen(COProtokollServer* pRePagServer, STFeld& stMaxFeld)
{
  STDSEinfugen stDSEinfugen; BYTE ucSpalte, ucMaxSpalte;
  pRePagServer->Lese(&stDSEinfugen.ucBackup, BY_BYTE);
  pRePagServer->Lese(&stDSEinfugen.ucTabelle, BY_BYTE);
  pRePagServer->Lese(&ucMaxSpalte, BY_BYTE);
  stDSEinfugen.ulBytes = 2;
  stDSEinfugen.vpstFelder = (STFeld*)VMBlock(BY_STFeld * vstTabellen[stDSEinfugen.ucTabelle].ucSpalten);
  for(ucSpalte = 0; ucSpalte < vstTabellen[stDSEinfugen.ucTabelle].ucSpalten; ucSpalte++)
    ErstelleDatenFelder(vstTabellen[stDSEinfugen.ucTabelle].vucStatusSpalten[ucSpalte], stDSEinfugen.vpstFelder[ucSpalte].ulLange, stDSEinfugen.vpstFelder[ucSpalte].vbWert);

  for(ucSpalte = 0; ucSpalte < vstTabellen[stDSEinfugen.ucTabelle].ucSpalten; ucSpalte++){
    switch(FeldTyp(vstTabellen[stDSEinfugen.ucTabelle].vucStatusSpalten[ucSpalte])){
      case FT_SHORTSTR:
				pRePagServer->Lese(&stDSEinfugen.vpstFelder[ucSpalte].ulLange, BY_BYTE); stDSEinfugen.ulBytes++;
        if(stDSEinfugen.vpstFelder[ucSpalte].ulLange){
          stDSEinfugen.vpstFelder[ucSpalte].vbWert = VMBlock(stDSEinfugen.vpstFelder[ucSpalte].ulLange);
          pRePagServer->Lese(stDSEinfugen.vpstFelder[ucSpalte].vbWert, stDSEinfugen.vpstFelder[ucSpalte].ulLange);
          stDSEinfugen.ulBytes += stDSEinfugen.vpstFelder[ucSpalte].ulLange;
        }	break;
      case FT_MEMOSTR:
				pRePagServer->Lese(&stDSEinfugen.vpstFelder[ucSpalte].ulLange, BY_USHORT); stDSEinfugen.ulBytes += BY_USHORT;
        if(stDSEinfugen.vpstFelder[ucSpalte].ulLange){
          stDSEinfugen.vpstFelder[ucSpalte].vbWert = VMBlock(stDSEinfugen.vpstFelder[ucSpalte].ulLange);
          pRePagServer->Lese(stDSEinfugen.vpstFelder[ucSpalte].vbWert, stDSEinfugen.vpstFelder[ucSpalte].ulLange);
          stDSEinfugen.ulBytes += stDSEinfugen.vpstFelder[ucSpalte].ulLange;
        }	break;
      case FT_SMALLIMAGE:
				pRePagServer->Lese(&stDSEinfugen.vpstFelder[ucSpalte].ulLange, BY_USHORT); stDSEinfugen.ulBytes += BY_USHORT;
        if(stDSEinfugen.vpstFelder[ucSpalte].ulLange){
          stDSEinfugen.vpstFelder[ucSpalte].vbWert = VMBlock(stDSEinfugen.vpstFelder[ucSpalte].ulLange);
          pRePagServer->Lese(stDSEinfugen.vpstFelder[ucSpalte].vbWert, stDSEinfugen.vpstFelder[ucSpalte].ulLange);
          stDSEinfugen.ulBytes += stDSEinfugen.vpstFelder[ucSpalte].ulLange + 23;
        }	break;
      case FT_VIDEO:
      case FT_AUDIO:
      case FT_DOCUMENT:
      case FT_BIGIMAGE:
      case FT_LONGSTR: 
				pRePagServer->Lese(&stDSEinfugen.vpstFelder[ucSpalte].ulLange, BY_ULONG); stDSEinfugen.ulBytes += BY_ULONG;
        if(stDSEinfugen.vpstFelder[ucSpalte].ulLange){
          stDSEinfugen.vpstFelder[ucSpalte].vbWert = VMBlock(stDSEinfugen.vpstFelder[ucSpalte].ulLange);
          pRePagServer->Lese(stDSEinfugen.vpstFelder[ucSpalte].vbWert, stDSEinfugen.vpstFelder[ucSpalte].ulLange);
          stDSEinfugen.ulBytes += stDSEinfugen.vpstFelder[ucSpalte].ulLange + 25;
        }	break;
      default:
				pRePagServer->Lese(stDSEinfugen.vpstFelder[ucSpalte].vbWert, stDSEinfugen.vpstFelder[ucSpalte].ulLange);
        stDSEinfugen.ulBytes += stDSEinfugen.vpstFelder[ucSpalte].ulLange;
    }
  }
  MaxFeld(stDSEinfugen, pRePagServer->ucInfo, stMaxFeld, ucMaxSpalte);

  if(TabelleAndern(stDSEinfugen, pRePagServer->ucInfo)) FehlerEintrag(pBasisServer->asName, "DBEngine_DatenSatzMaxEinfugen", pRePagServer->ucInfo);
  AnderungFreigeben(stDSEinfugen); return pRePagServer->ucInfo;
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::MaxFeld(_In_ STDSEinfugen& stDSEinfugen, _Inout_ BYTE& ucInfo, _Inout_ STFeld& stMaxFeld, _In_ BYTE ucMaxSpalte)
{
  ErstelleDatenFelder(vstTabellen[stDSEinfugen.ucTabelle].vucStatusSpalten[ucMaxSpalte], stMaxFeld.ulLange, stMaxFeld.vbWert);

  EnterCriticalSection(&vstTabellen[stDSEinfugen.ucTabelle].csTabelle); stDSEinfugen.bGesperrt = true;
  stDSEinfugen.pvDatenSatz = vstTabellen[stDSEinfugen.ucTabelle].vlTabelle->IteratorToBegin(); stDSEinfugen.pvVorherigerDS = nullptr;
  if(!((STDBSatz*)vstTabellen[stDSEinfugen.ucTabelle].vlTabelle->Element(stDSEinfugen.pvDatenSatz))->vstDBFelder[ucMaxSpalte].stFeld.vbWert){
    LeseFeld(stDSEinfugen.ucTabelle, stDSEinfugen.pvDatenSatz, ucMaxSpalte, ucInfo);
    ((STDBSatz*)vstTabellen[stDSEinfugen.ucTabelle].vlTabelle->Element(stDSEinfugen.pvDatenSatz))->vstDBFelder[ucMaxSpalte].ucTTL = DB_STDTTL;
  }
  MemCopy(stMaxFeld.vbWert, ((STDBSatz*)vstTabellen[stDSEinfugen.ucTabelle].vlTabelle->Element(stDSEinfugen.pvDatenSatz))->
          vstDBFelder[ucMaxSpalte].stFeld.vbWert, stMaxFeld.ulLange);
  vstTabellen[stDSEinfugen.ucTabelle].vlTabelle->NextElement(stDSEinfugen.pvDatenSatz, stDSEinfugen.pvVorherigerDS);
  while(stDSEinfugen.pvDatenSatz){
    if(!((STDBSatz*)vstTabellen[stDSEinfugen.ucTabelle].vlTabelle->Element(stDSEinfugen.pvDatenSatz))->vstDBFelder[ucMaxSpalte].stFeld.vbWert){
      LeseFeld(stDSEinfugen.ucTabelle, stDSEinfugen.pvDatenSatz, ucMaxSpalte, ucInfo);
      ((STDBSatz*)vstTabellen[stDSEinfugen.ucTabelle].vlTabelle->Element(stDSEinfugen.pvDatenSatz))->vstDBFelder[ucMaxSpalte].ucTTL = DB_STDTTL;
    }
    if(FeldVergleich(vstTabellen[stDSEinfugen.ucTabelle].vucStatusSpalten[ucMaxSpalte],
      ((STDBSatz*)vstTabellen[stDSEinfugen.ucTabelle].vlTabelle->Element(stDSEinfugen.pvDatenSatz))->
                     vstDBFelder[ucMaxSpalte].stFeld, stMaxFeld) > 0){
      MemCopy(stMaxFeld.vbWert, ((STDBSatz*)vstTabellen[stDSEinfugen.ucTabelle].vlTabelle->Element(stDSEinfugen.pvDatenSatz))->
              vstDBFelder[ucMaxSpalte].stFeld.vbWert, stMaxFeld.ulLange);
    }
    vstTabellen[stDSEinfugen.ucTabelle].vlTabelle->NextElement(stDSEinfugen.pvDatenSatz, stDSEinfugen.pvVorherigerDS);
  }
  COComma4* vk4Temp = nullptr; COComma4_80* vk4gTemp = nullptr;
  switch(FeldTyp(vstTabellen[stDSEinfugen.ucTabelle].vucStatusSpalten[ucMaxSpalte])){
    case FT_CHAR      :	(*(char*)stMaxFeld.vbWert)++; break;
    case FT_BYTE      :	(*(PBYTE)stMaxFeld.vbWert)++; break;
    case FT_SHORT     :	(*(PSHORT)stMaxFeld.vbWert)++; break;
    case FT_USHORT    :	(*(PUSHORT)stMaxFeld.vbWert)++; break;
    case FT_LONG      :	(*(PLONG)stMaxFeld.vbWert)++; break;
    case FT_ULONG     :	(*(PULONG)stMaxFeld.vbWert)++; break;
    case FT_LONGLONG  :	(*(PLONGLONG)stMaxFeld.vbWert)++; break;
    case FT_FLOAT     :	(*(float*)stMaxFeld.vbWert)++; break;
    case FT_DOUBLE    :	(*(double*)stMaxFeld.vbWert)++; break;
    case FT_COMMA4    :	vk4Temp = COComma4V(); vk4Temp->Write(stMaxFeld.vbWert); *vk4Temp++; vk4Temp->Read(stMaxFeld.vbWert); break;
    case FT_COMMA4_80 :	vk4gTemp = COComma4_80V(); vk4gTemp->Write(stMaxFeld.vbWert); *vk4gTemp++; vk4gTemp->Read(stMaxFeld.vbWert); break;
  }
  MemCopy(stDSEinfugen.vpstFelder[ucMaxSpalte].vbWert, stMaxFeld.vbWert, stMaxFeld.ulLange);
  if(vk4Temp) VMFreiV(vk4Temp); if(vk4gTemp) VMFreiV(vk4gTemp);
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::FelderErstellen(STDSEinfugen& stDSEinfugen)
{
  stDSEinfugen.ulBytes = 2; stDSEinfugen.ucBackup = 0; stDSEinfugen.bGesperrt = false;
  stDSEinfugen.vpstFelder = (STFeld*)VMBlock(BY_STFeld * vstTabellen[stDSEinfugen.ucTabelle].ucSpalten);
  for(BYTE ucSpalte = 0; ucSpalte < vstTabellen[stDSEinfugen.ucTabelle].ucSpalten; ucSpalte++)
    ErstelleDatenFelder(vstTabellen[stDSEinfugen.ucTabelle].vucStatusSpalten[ucSpalte], stDSEinfugen.vpstFelder[ucSpalte].ulLange, stDSEinfugen.vpstFelder[ucSpalte].vbWert);
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::FelderLoschen(STDSEinfugen& stDSEinfugen)
{
  if(stDSEinfugen.vpstFelder){
    for(BYTE ucSpalte = 0; ucSpalte < vstTabellen[stDSEinfugen.ucTabelle].ucSpalten; ucSpalte++){
      if(stDSEinfugen.vpstFelder[ucSpalte].vbWert) VMFrei(stDSEinfugen.vpstFelder[ucSpalte].vbWert);
    }
    VMFrei(stDSEinfugen.vpstFelder);
  }
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::FeldEinfugen(STDSEinfugen& stDSEinfugen, BYTE ucSpalte, COProtokollServer* pRePagServer)
{
  switch(FeldTyp(vstTabellen[stDSEinfugen.ucTabelle].vucStatusSpalten[ucSpalte])){
    case FT_SHORTSTR:
			pRePagServer->Lese(&stDSEinfugen.vpstFelder[ucSpalte].ulLange, BY_BYTE); stDSEinfugen.ulBytes++;
			if(stDSEinfugen.vpstFelder[ucSpalte].ulLange){
				stDSEinfugen.vpstFelder[ucSpalte].vbWert = VMBlock(stDSEinfugen.vpstFelder[ucSpalte].ulLange);
				pRePagServer->Lese(stDSEinfugen.vpstFelder[ucSpalte].vbWert, stDSEinfugen.vpstFelder[ucSpalte].ulLange);
				stDSEinfugen.ulBytes += stDSEinfugen.vpstFelder[ucSpalte].ulLange;
			}	break;
    case FT_MEMOSTR:
			pRePagServer->Lese(&stDSEinfugen.vpstFelder[ucSpalte].ulLange, BY_USHORT); stDSEinfugen.ulBytes += BY_USHORT;
      if(stDSEinfugen.vpstFelder[ucSpalte].ulLange){
        stDSEinfugen.vpstFelder[ucSpalte].vbWert = VMBlock(stDSEinfugen.vpstFelder[ucSpalte].ulLange);
        pRePagServer->Lese(stDSEinfugen.vpstFelder[ucSpalte].vbWert, stDSEinfugen.vpstFelder[ucSpalte].ulLange);
        stDSEinfugen.ulBytes += stDSEinfugen.vpstFelder[ucSpalte].ulLange;
      }	break;
    case FT_SMALLIMAGE:
      pRePagServer->Lese(&stDSEinfugen.vpstFelder[ucSpalte].ulLange, BY_USHORT); stDSEinfugen.ulBytes += BY_USHORT;
      if(stDSEinfugen.vpstFelder[ucSpalte].ulLange){
        stDSEinfugen.vpstFelder[ucSpalte].vbWert = VMBlock(stDSEinfugen.vpstFelder[ucSpalte].ulLange);
        pRePagServer->Lese(stDSEinfugen.vpstFelder[ucSpalte].vbWert, stDSEinfugen.vpstFelder[ucSpalte].ulLange);
        stDSEinfugen.ulBytes += stDSEinfugen.vpstFelder[ucSpalte].ulLange + 23;
      }	break;
    case FT_VIDEO:
    case FT_AUDIO:
    case FT_DOCUMENT:
    case FT_BIGIMAGE:
    case FT_LONGSTR:
			pRePagServer->Lese(&stDSEinfugen.vpstFelder[ucSpalte].ulLange, BY_ULONG); stDSEinfugen.ulBytes += BY_ULONG;
      if(stDSEinfugen.vpstFelder[ucSpalte].ulLange){
        stDSEinfugen.vpstFelder[ucSpalte].vbWert = VMBlock(stDSEinfugen.vpstFelder[ucSpalte].ulLange);
        pRePagServer->Lese(stDSEinfugen.vpstFelder[ucSpalte].vbWert, stDSEinfugen.vpstFelder[ucSpalte].ulLange);
        stDSEinfugen.ulBytes += stDSEinfugen.vpstFelder[ucSpalte].ulLange + 25;
      }	break;
    default:
			pRePagServer->Lese(stDSEinfugen.vpstFelder[ucSpalte].vbWert, stDSEinfugen.vpstFelder[ucSpalte].ulLange);
      stDSEinfugen.ulBytes += stDSEinfugen.vpstFelder[ucSpalte].ulLange;
  }
}
//------------------------------------------------------------------------------------------------------------------------------------------
unsigned char __vectorcall COBasisServer::TabelleAndern(_In_ STDSEinfugen& stDSEinfugen, _Inout_ BYTE& ucInfo)
{
  if(!stDSEinfugen.bGesperrt) EnterCriticalSection(&vstTabellen[stDSEinfugen.ucTabelle].csTabelle);
  stDSEinfugen.pvDatenSatz = vstTabellen[stDSEinfugen.ucTabelle].vlTabelle->IteratorToBegin(); stDSEinfugen.pvVorherigerDS = nullptr; BYTE ucSpalte; char cVergleich;
  while(stDSEinfugen.pvDatenSatz){
    for(ucSpalte = 0; ucSpalte <= vstTabellen[stDSEinfugen.ucTabelle].ucLetztesSortierFeld; ucSpalte++){
      cVergleich = FeldVergleich(vstTabellen[stDSEinfugen.ucTabelle].vucStatusSpalten[ucSpalte], _Datenfeld_Einfugen, stDSEinfugen.vpstFelder[ucSpalte]);
      if(cVergleich < 0) break;
      else if(cVergleich > 0){
        if(DatenSatzSchreiben(stDSEinfugen, ucInfo)) return ucInfo;
#ifndef HCORE
        if(BDoppel && !stDSEinfugen.ucBackup) DatensatzBackup(stDSEinfugen, ucInfo);
#endif
        return ucInfo;
      }
    }
    vstTabellen[stDSEinfugen.ucTabelle].vlTabelle->NextElement(stDSEinfugen.pvDatenSatz, stDSEinfugen.pvVorherigerDS);
  }
  if(DatenSatzSchreiben(stDSEinfugen, ucInfo)) return ucInfo;
#ifndef HCORE
  if(BDoppel && !stDSEinfugen.ucBackup) DatensatzBackup(stDSEinfugen, ucInfo);
#endif
  return ucInfo;
}
//------------------------------------------------------------------------------------------------------------------------------------------
unsigned char __vectorcall COBasisServer::DatenSatzSchreiben(STDSEinfugen& stDSEinfugen, BYTE& ucInfo)
{
  long lDifferenz = 0, lBufferPointer = 0; ULONG ulBytes = 0; LARGE_INTEGER liBytes_File;
  COStringA* vasBilddatei = 0; VMBLOCK vbEndung, vbExterneDatei; FILETIME ftDatei; char c11Zahl[11]; HANDLE hDatei; char cVersuche;
  VMBLOCK vbBuffer = VMBlock(vstTabellen[stDSEinfugen.ucTabelle].ucSpalten * 4 + 4);

  STDBSatz* vstDBSatz = (STDBSatz*)VMBlock(vmDBFelder, BY_STDBSatz);
  vstDBSatz->ulNummer = vstTabellen[stDSEinfugen.ucTabelle].vlTabelle->Number() + 1;
  vstDBSatz->vstDBFelder = (STDBFeld*)VMBlock(vmDBFelder, BY_STDBFeld * vstTabellen[stDSEinfugen.ucTabelle].ucSpalten);
  InitializeCriticalSection(&vstDBSatz->csDatensatz);

  for(BYTE ucSpalte = 0; ucSpalte < vstTabellen[stDSEinfugen.ucTabelle].ucSpalten; ucSpalte++){
    switch(FeldTyp(vstTabellen[stDSEinfugen.ucTabelle].vucStatusSpalten[ucSpalte])){
      case FT_SMALLIMAGE:
				if(stDSEinfugen.vpstFelder[ucSpalte].ulLange){
					vasBilddatei = COStringAV();
					if(!stDSEinfugen.ucBackup){
						vstDBSatz->vstDBFelder[ucSpalte].stFeld.vbWert = VMBlock(vmDBFelder, stDSEinfugen.vpstFelder[ucSpalte].ulLange + 23);
            ulBytes = *(PBYTE)stDSEinfugen.vpstFelder[ucSpalte].vbWert + 1;
						stDSEinfugen.vpstFelder[ucSpalte].ulLange -= ulBytes;
						vstDBSatz->vstDBFelder[ucSpalte].stFeld.ulLange = ulBytes + 23;
						vbEndung = VMBlock(ulBytes); vbEndung[*(PBYTE)stDSEinfugen.vpstFelder[ucSpalte].vbWert] = 0;
						MemCopy(vbEndung, &stDSEinfugen.vpstFelder[ucSpalte].vbWert[1], *(PBYTE)stDSEinfugen.vpstFelder[ucSpalte].vbWert);
						MemCopy(vstDBSatz->vstDBFelder[ucSpalte].stFeld.vbWert, &stDSEinfugen.vpstFelder[ucSpalte].ulLange, BY_USHORT);
						MemCopy(&vstDBSatz->vstDBFelder[ucSpalte].stFeld.vbWert[2], stDSEinfugen.vpstFelder[ucSpalte].vbWert, BY_BYTE);

						GetSystemTimeAsFileTime(&ftDatei);
						*vasBilddatei = ULONGtoCHAR(c11Zahl, ftDatei.dwHighDateTime);
						*vasBilddatei += ULONGtoCHAR(c11Zahl, ftDatei.dwLowDateTime);
						*vasBilddatei += ULONGtoCHAR(c11Zahl, ZufallZahl(10, 99));
						if(vasBilddatei->Length() > 20) vasBilddatei->Delete(21, vasBilddatei->Length() - 20);
						while(vasBilddatei->Length() < 20) *vasBilddatei += ULONGtoCHAR(c11Zahl, ZufallZahl(0, 9));
						*vasBilddatei += "."; *vasBilddatei += vbEndung; VMFrei(vbEndung);
						MemCopy(&vstDBSatz->vstDBFelder[ucSpalte].stFeld.vbWert[3], vasBilddatei->c_Str(), vasBilddatei->Length());
						MemCopy(&vstDBSatz->vstDBFelder[ucSpalte].stFeld.vbWert[vstDBSatz->vstDBFelder[ucSpalte].stFeld.ulLange],
										&stDSEinfugen.vpstFelder[ucSpalte].vbWert[ulBytes], stDSEinfugen.vpstFelder[ucSpalte].ulLange);
					}
					else{
						vstDBSatz->vstDBFelder[ucSpalte].stFeld.vbWert = VMBlock(vmDBFelder, stDSEinfugen.vpstFelder[ucSpalte].ulLange);
						MemCopy(vstDBSatz->vstDBFelder[ucSpalte].stFeld.vbWert, stDSEinfugen.vpstFelder[ucSpalte].vbWert, stDSEinfugen.vpstFelder[ucSpalte].ulLange);
						vstDBSatz->vstDBFelder[ucSpalte].stFeld.ulLange = stDSEinfugen.vpstFelder[ucSpalte].ulLange - *(PUSHORT)stDSEinfugen.vpstFelder[ucSpalte].vbWert;

						vasBilddatei->SetLength(*(PBYTE)&stDSEinfugen.vpstFelder[ucSpalte].vbWert[2] + 21);
						MemCopy(vasBilddatei->c_Str(), &stDSEinfugen.vpstFelder[ucSpalte].vbWert[3], *(PBYTE)&stDSEinfugen.vpstFelder[ucSpalte].vbWert[2] + 21);

						stDSEinfugen.vpstFelder[ucSpalte].ulLange = *(PUSHORT)stDSEinfugen.vpstFelder[ucSpalte].vbWert;
					}
					vasBilddatei->Insert(vasExternDateipfad, 0);

					cVersuche = 4;
					do{
						ucInfo = DB_KEINFEHLER;
						if(INVALID_HANDLE_VALUE != (hDatei = CreateFile(vasBilddatei->c_Str(), GENERIC_WRITE, 0, NULL, CREATE_NEW,
																														FILE_FLAG_OVERLAPPED | FILE_ATTRIBUTE_ARCHIVE | FILE_FLAG_WRITE_THROUGH, NULL))){
							SchreibeDatei(hDatei, &vstDBSatz->vstDBFelder[ucSpalte].stFeld.vbWert[vstDBSatz->vstDBFelder[ucSpalte].stFeld.ulLange],
														stDSEinfugen.vpstFelder[ucSpalte].ulLange, 0, ucInfo);
							CloseHandle(hDatei);
						}
						else ucInfo = DB_DATEIFEHLER;

						if(ucInfo){
							if(INVALID_HANDLE_VALUE != hDatei) CloseHandle(hDatei);
							if(--cVersuche == 0){
								VMFrei(vbBuffer); BYTE ucFehlercode = ucInfo;
								for(BYTE ucSpalte_RB = 0; ucSpalte_RB <= ucSpalte; ucSpalte_RB++){
									if(vstDBSatz->vstDBFelder[ucSpalte_RB].stFeld.vbWert){
										switch(FeldTyp(vstTabellen[stDSEinfugen.ucTabelle].vucStatusSpalten[ucSpalte_RB])){
											case FT_SMALLIMAGE:
												ulBytes = vasExternDateipfad->Length() + *(PBYTE)&vstDBSatz->vstDBFelder[ucSpalte_RB].stFeld.vbWert[2] + 22;
												vbExterneDatei = VMBlock(ulBytes--); vbExterneDatei[ulBytes] = 0;
												MemCopy(vbExterneDatei, vasExternDateipfad->c_Str(), vasExternDateipfad->Length());
												MemCopy(&vbExterneDatei[vasExternDateipfad->Length()], &vstDBSatz->vstDBFelder[ucSpalte_RB].stFeld.vbWert[3],
																*(PBYTE)&vstDBSatz->vstDBFelder[ucSpalte_RB].stFeld.vbWert[2] + 21);

												cVersuche = 4;
												do{
													if(!DeleteFile(vbExterneDatei)){
														ucInfo = DB_DATEIFEHLER;
														if(--cVersuche == 0){
															COStringA asEintrag(cDBEngine); asEintrag += "DatenSatzSchreibenEinfugen /Fehlerstelle: 1 - ";
															asEintrag += cKeinLoschzugriff; asEintrag += vbExterneDatei; asEintrag += " - Manuelles löschen notwendig";
                              FehlerEintrag(pBasisServer->asName, asEintrag.c_Str(), ucInfo); ucInfo = 0;
														}
														Sleep(1000);
													}
													else ucInfo = DB_KEINFEHLER;
												}
												while(ucInfo);
												VMFrei(vbExterneDatei);	break;
											case FT_VIDEO:
											case FT_AUDIO:
											case FT_DOCUMENT:
											case FT_BIGIMAGE:
											case FT_LONGSTR: 
												ulBytes = vasExternDateipfad->Length() + *(PBYTE)&vstDBSatz->vstDBFelder[ucSpalte_RB].stFeld.vbWert[4] + 22;
												vbExterneDatei = VMBlock(ulBytes--); vbExterneDatei[ulBytes] = 0;
												MemCopy(vbExterneDatei, vasExternDateipfad->c_Str(), vasExternDateipfad->Length());
												MemCopy(&vbExterneDatei[vasExternDateipfad->Length()], &vstDBSatz->vstDBFelder[ucSpalte_RB].stFeld.vbWert[5],
																*(PBYTE)&vstDBSatz->vstDBFelder[ucSpalte_RB].stFeld.vbWert[4] + 21);

												cVersuche = 4;
												do{
													if(!DeleteFile(vbExterneDatei)){
														ucInfo = DB_DATEIFEHLER;
														if(--cVersuche == 0){
															COStringA asEintrag(cDBEngine); asEintrag += "DatenSatzSchreibenEinfugen /Fehlerstelle: 2 - ";
															asEintrag += cKeinLoschzugriff; asEintrag += vbExterneDatei; asEintrag += " - Manuelles löschen notwendig";
                              FehlerEintrag(pBasisServer->asName, asEintrag.c_Str(), ucInfo); ucInfo = 0;
														}
														Sleep(1000);
													}
													else ucInfo = DB_KEINFEHLER;
												}
												while(ucInfo);
												VMFrei(vbExterneDatei);	break;
										}
										VMFreiS(vmDBFelder, vstDBSatz->vstDBFelder[ucSpalte_RB].stFeld.vbWert);
									}
								}
								VMFreiS(vmDBFelder, vstDBSatz->vstDBFelder); DeleteCriticalSection(&vstDBSatz->csDatensatz); VMFreiS(vmDBFelder, vstDBSatz);
								COStringA asEintrag(cDBEngine); asEintrag += "DatenSatzSchreibenEinfugen /Fehlerstelle: 3 - ";
								asEintrag += cKeinSchreibzugriff; asEintrag += vasBilddatei->c_Str(); VMFreiV(vasBilddatei);
                FehlerEintrag(pBasisServer->asName, asEintrag.c_Str(), ucInfo); ucInfo = ucFehlercode; return ucInfo;
							}
							Sleep(1000);
						}
					}
					while(ucInfo);
					VMFreiV(vasBilddatei);

          if(BDoppel && !stDSEinfugen.ucBackup){
            ULONG ulNeueLange = vstDBSatz->vstDBFelder[ucSpalte].stFeld.ulLange + ulBytes;
            VMBLOCK vbTemp = VMBlock(ulNeueLange + stDSEinfugen.vpstFelder[ucSpalte].ulLange + 4);
            MemCopy(vbTemp, &ulNeueLange, BY_ULONG);
            MemCopy(&vbTemp[4], vstDBSatz->vstDBFelder[ucSpalte].stFeld.vbWert, ulNeueLange);
            MemCopy(&vbTemp[ulNeueLange + 4], &stDSEinfugen.vpstFelder[ucSpalte].vbWert[ulBytes * 2], stDSEinfugen.vpstFelder[ucSpalte].ulLange);
            VMFrei(stDSEinfugen.vpstFelder[ucSpalte].vbWert);
            stDSEinfugen.vpstFelder[ucSpalte].vbWert = vbTemp;
            stDSEinfugen.vpstFelder[ucSpalte].ulLange = vstDBSatz->vstDBFelder[ucSpalte].stFeld.ulLange;
          }
          else{
            stDSEinfugen.vpstFelder[ucSpalte].ulLange = vstDBSatz->vstDBFelder[ucSpalte].stFeld.ulLange;
            VMFrei(stDSEinfugen.vpstFelder[ucSpalte].vbWert);
            stDSEinfugen.vpstFelder[ucSpalte].vbWert = VMBlock(stDSEinfugen.vpstFelder[ucSpalte].ulLange + ulBytes);
            MemCopy(stDSEinfugen.vpstFelder[ucSpalte].vbWert, vstDBSatz->vstDBFelder[ucSpalte].stFeld.vbWert, stDSEinfugen.vpstFelder[ucSpalte].ulLange + ulBytes);
          }
				}
        else vstDBSatz->vstDBFelder[ucSpalte].stFeld.ulLange = stDSEinfugen.vpstFelder[ucSpalte].ulLange;
        break;
      case FT_VIDEO:
      case FT_AUDIO:
      case FT_DOCUMENT:
      case FT_BIGIMAGE:
      case FT_LONGSTR:
        if(stDSEinfugen.vpstFelder[ucSpalte].ulLange){
          vasBilddatei = COStringAV();
          if(!stDSEinfugen.ucBackup){
            vstDBSatz->vstDBFelder[ucSpalte].stFeld.vbWert = VMBlock(vmDBFelder, stDSEinfugen.vpstFelder[ucSpalte].ulLange + 25);
            ulBytes = *(PBYTE)stDSEinfugen.vpstFelder[ucSpalte].vbWert + 1;
            stDSEinfugen.vpstFelder[ucSpalte].ulLange -= ulBytes;
            vstDBSatz->vstDBFelder[ucSpalte].stFeld.ulLange = ulBytes + 25;
            vbEndung = VMBlock(ulBytes); vbEndung[ulBytes - 1] = 0;
            MemCopy(vbEndung, &stDSEinfugen.vpstFelder[ucSpalte].vbWert[1], ulBytes - 1);
            MemCopy(vstDBSatz->vstDBFelder[ucSpalte].stFeld.vbWert, &stDSEinfugen.vpstFelder[ucSpalte].ulLange, BY_ULONG);
            MemCopy(&vstDBSatz->vstDBFelder[ucSpalte].stFeld.vbWert[4], stDSEinfugen.vpstFelder[ucSpalte].vbWert, BY_BYTE);

            GetSystemTimeAsFileTime(&ftDatei);
            *vasBilddatei = ULONGtoCHAR(c11Zahl, ftDatei.dwHighDateTime);
            *vasBilddatei += ULONGtoCHAR(c11Zahl, ftDatei.dwLowDateTime);
            *vasBilddatei += ULONGtoCHAR(c11Zahl, ZufallZahl(10, 99));
            if(vasBilddatei->Length() > 20) vasBilddatei->Delete(21, vasBilddatei->Length() - 20);
            while(vasBilddatei->Length() < 20) *vasBilddatei += ULONGtoCHAR(c11Zahl, ZufallZahl(0, 9));
            *vasBilddatei += "."; *vasBilddatei += vbEndung; VMFrei(vbEndung);
            MemCopy(&vstDBSatz->vstDBFelder[ucSpalte].stFeld.vbWert[5], vasBilddatei->c_Str(), vasBilddatei->Length());
            MemCopy(&vstDBSatz->vstDBFelder[ucSpalte].stFeld.vbWert[vstDBSatz->vstDBFelder[ucSpalte].stFeld.ulLange],
                    &stDSEinfugen.vpstFelder[ucSpalte].vbWert[ulBytes], stDSEinfugen.vpstFelder[ucSpalte].ulLange);
          }
          else{
            vstDBSatz->vstDBFelder[ucSpalte].stFeld.vbWert = VMBlock(vmDBFelder, stDSEinfugen.vpstFelder[ucSpalte].ulLange);
            MemCopy(vstDBSatz->vstDBFelder[ucSpalte].stFeld.vbWert, stDSEinfugen.vpstFelder[ucSpalte].vbWert, stDSEinfugen.vpstFelder[ucSpalte].ulLange);
            vstDBSatz->vstDBFelder[ucSpalte].stFeld.ulLange = stDSEinfugen.vpstFelder[ucSpalte].ulLange - *(PULONG)stDSEinfugen.vpstFelder[ucSpalte].vbWert;

            vasBilddatei->SetLength(*(PBYTE)&stDSEinfugen.vpstFelder[ucSpalte].vbWert[4] + 21);
            MemCopy(vasBilddatei->c_Str(), &stDSEinfugen.vpstFelder[ucSpalte].vbWert[5], *(PBYTE)&stDSEinfugen.vpstFelder[ucSpalte].vbWert[4] + 21);

            stDSEinfugen.vpstFelder[ucSpalte].ulLange = *(PULONG)stDSEinfugen.vpstFelder[ucSpalte].vbWert;
          }
          vasBilddatei->Insert(vasExternDateipfad, 0);

          cVersuche = 4;
          do{
            ucInfo = DB_KEINFEHLER;
            if(INVALID_HANDLE_VALUE != (hDatei = CreateFile(vasBilddatei->c_Str(), GENERIC_WRITE, 0, NULL, CREATE_NEW,
                                                            FILE_FLAG_OVERLAPPED | FILE_ATTRIBUTE_ARCHIVE | FILE_FLAG_WRITE_THROUGH, NULL))){
              SchreibeDatei(hDatei, &vstDBSatz->vstDBFelder[ucSpalte].stFeld.vbWert[vstDBSatz->vstDBFelder[ucSpalte].stFeld.ulLange],
                            stDSEinfugen.vpstFelder[ucSpalte].ulLange, 0, ucInfo);
              CloseHandle(hDatei);
            }
            else ucInfo = DB_DATEIFEHLER;

            if(ucInfo){
              if(hDatei != INVALID_HANDLE_VALUE) CloseHandle(hDatei);
              if(--cVersuche == 0){
                VMFrei(vbBuffer); BYTE ucFehlercode = ucInfo;
                for(BYTE ucSpalte_RB = 0; ucSpalte_RB <= ucSpalte; ucSpalte_RB++){
                  if(vstDBSatz->vstDBFelder[ucSpalte_RB].stFeld.vbWert){
                    switch(FeldTyp(vstTabellen[stDSEinfugen.ucTabelle].vucStatusSpalten[ucSpalte_RB])){
                      case FT_SMALLIMAGE:
                        ulBytes = vasExternDateipfad->Length() + *(PBYTE)&vstDBSatz->vstDBFelder[ucSpalte_RB].stFeld.vbWert[2] + 22;
                        vbExterneDatei = VMBlock(ulBytes--); vbExterneDatei[ulBytes] = 0;
                        MemCopy(vbExterneDatei, vasExternDateipfad->c_Str(), vasExternDateipfad->Length());
                        MemCopy(&vbExterneDatei[vasExternDateipfad->Length()], &vstDBSatz->vstDBFelder[ucSpalte_RB].stFeld.vbWert[3],
                                *(PBYTE)&vstDBSatz->vstDBFelder[ucSpalte_RB].stFeld.vbWert[2] + 21);

                        cVersuche = 4;
                        do{
                          if(!DeleteFile(vbExterneDatei)){
                            ucInfo = DB_DATEIFEHLER;
                            if(--cVersuche == 0){
                              COStringA asEintrag(cDBEngine);
                              asEintrag += "DatenSatzSchreibenEinfugen /Fehlerstelle: 4 - ";
                              asEintrag += cKeinLoschzugriff; asEintrag += vbExterneDatei; asEintrag += " - Manuelles löschen notwendig";
                              FehlerEintrag(pBasisServer->asName, asEintrag.c_Str(), ucInfo); ucInfo = 0;
                            }
                            Sleep(1000);
                          }
                          else ucInfo = DB_KEINFEHLER;
                        }
                        while(ucInfo);
                        VMFrei(vbExterneDatei);
                        break;
                      case FT_VIDEO:
                      case FT_AUDIO:
                      case FT_DOCUMENT:
                      case FT_BIGIMAGE:
                      case FT_LONGSTR:
                        ulBytes = vasExternDateipfad->Length() + *(PBYTE)&vstDBSatz->vstDBFelder[ucSpalte_RB].stFeld.vbWert[4] + 22;
                        vbExterneDatei = VMBlock(ulBytes--); vbExterneDatei[ulBytes] = 0;
                        MemCopy(vbExterneDatei, vasExternDateipfad->c_Str(), vasExternDateipfad->Length());
                        MemCopy(&vbExterneDatei[vasExternDateipfad->Length()], &vstDBSatz->vstDBFelder[ucSpalte_RB].stFeld.vbWert[5],
                                *(PBYTE)&vstDBSatz->vstDBFelder[ucSpalte_RB].stFeld.vbWert[4] + 21);

                        cVersuche = 4;
                        do{
                          if(!DeleteFile(vbExterneDatei)){
                            ucInfo = DB_DATEIFEHLER;
                            if(--cVersuche == 0){
                              COStringA asEintrag(cDBEngine);	asEintrag += "DatenSatzSchreibenEinfugen /Fehlerstelle: 5 - ";
                              asEintrag += cKeinLoschzugriff; asEintrag += vbExterneDatei; asEintrag += " - Manuelles löschen notwendig";
                              FehlerEintrag(pBasisServer->asName, asEintrag.c_Str(), ucInfo); ucInfo = 0;
                            }
                            Sleep(1000);
                          }
                          else ucInfo = DB_KEINFEHLER;
                        }
                        while(ucInfo);
                        VMFrei(vbExterneDatei);
                        break;
                    }
                    VMFreiS(vmDBFelder, vstDBSatz->vstDBFelder[ucSpalte_RB].stFeld.vbWert);
                  }
                }
                VMFreiS(vmDBFelder, vstDBSatz->vstDBFelder); DeleteCriticalSection(&vstDBSatz->csDatensatz); VMFreiS(vmDBFelder, vstDBSatz);
                COStringA asEintrag(cDBEngine); asEintrag += "DatenSatzSchreibenEinfugen /Fehlerstelle: 6 - ";
                asEintrag += cKeinSchreibzugriff; asEintrag += vasBilddatei->c_Str(); VMFreiV(vasBilddatei);
                FehlerEintrag(pBasisServer->asName, asEintrag.c_Str(), ucInfo); ucInfo = ucFehlercode; return ucInfo;
              }
              Sleep(1000);
            }
          }
          while(ucInfo);
          VMFreiV(vasBilddatei);

          if(BDoppel && !stDSEinfugen.ucBackup){
            ULONG ulNeueLange = vstDBSatz->vstDBFelder[ucSpalte].stFeld.ulLange + ulBytes;
            VMBLOCK vbTemp = VMBlock(ulNeueLange + stDSEinfugen.vpstFelder[ucSpalte].ulLange + 4);
            MemCopy(vbTemp, &ulNeueLange, BY_ULONG);
            MemCopy(&vbTemp[4], vstDBSatz->vstDBFelder[ucSpalte].stFeld.vbWert, ulNeueLange);
            MemCopy(&vbTemp[ulNeueLange + 4], &stDSEinfugen.vpstFelder[ucSpalte].vbWert[ulBytes * 2], stDSEinfugen.vpstFelder[ucSpalte].ulLange);
            VMFrei(stDSEinfugen.vpstFelder[ucSpalte].vbWert);
            stDSEinfugen.vpstFelder[ucSpalte].vbWert = vbTemp;
            stDSEinfugen.vpstFelder[ucSpalte].ulLange = vstDBSatz->vstDBFelder[ucSpalte].stFeld.ulLange;
          }
          else{
            stDSEinfugen.vpstFelder[ucSpalte].ulLange = vstDBSatz->vstDBFelder[ucSpalte].stFeld.ulLange;
            VMFrei(stDSEinfugen.vpstFelder[ucSpalte].vbWert);
            stDSEinfugen.vpstFelder[ucSpalte].vbWert = VMBlock(stDSEinfugen.vpstFelder[ucSpalte].ulLange + ulBytes);
            MemCopy(stDSEinfugen.vpstFelder[ucSpalte].vbWert, vstDBSatz->vstDBFelder[ucSpalte].stFeld.vbWert, stDSEinfugen.vpstFelder[ucSpalte].ulLange + ulBytes);
          }
				}
        else vstDBSatz->vstDBFelder[ucSpalte].stFeld.ulLange = stDSEinfugen.vpstFelder[ucSpalte].ulLange;
        break;
      default:
				vstDBSatz->vstDBFelder[ucSpalte].stFeld.ulLange = stDSEinfugen.vpstFelder[ucSpalte].ulLange;
        vstDBSatz->vstDBFelder[ucSpalte].stFeld.vbWert = VMBlock(vmDBFelder, stDSEinfugen.vpstFelder[ucSpalte].ulLange);
        MemCopy(vstDBSatz->vstDBFelder[ucSpalte].stFeld.vbWert, stDSEinfugen.vpstFelder[ucSpalte].vbWert, stDSEinfugen.vpstFelder[ucSpalte].ulLange);
    }
    lDifferenz += vstDBSatz->vstDBFelder[ucSpalte].stFeld.ulLange;
    if(!ucSpalte) vstDBSatz->vstDBFelder[ucSpalte].lPosition = vplLetztePositionTab[stDSEinfugen.ucTabelle];
    else vstDBSatz->vstDBFelder[ucSpalte].lPosition = vstDBSatz->vstDBFelder[ucSpalte - 1].lPosition + vstDBSatz->vstDBFelder[ucSpalte - 1].stFeld.ulLange;
    MemCopy(&vbBuffer[lBufferPointer], &vstDBSatz->vstDBFelder[ucSpalte].lPosition, BY_LONG);
    lBufferPointer += BY_LONG;
    if(vstTabellen[stDSEinfugen.ucTabelle].vucStatusSpalten[ucSpalte] > FT_SORTDOWN) vstDBSatz->vstDBFelder[ucSpalte].ucTTL = 0xFF;
    else vstDBSatz->vstDBFelder[ucSpalte].ucTTL = DB_STDTTL;
  }

  vplLetztePositionTab[stDSEinfugen.ucTabelle] += lDifferenz;
  MemCopy(&vbBuffer[lBufferPointer], &vplLetztePositionTab[stDSEinfugen.ucTabelle], BY_LONG);

  cVersuche = 4;
  do{
    ucInfo = DB_KEINFEHLER;
    if(INVALID_HANDLE_VALUE != (hDatei = CreateFile(vstTabellen[stDSEinfugen.ucTabelle].vbDateiName_dbi, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING,
                                                    FILE_FLAG_OVERLAPPED | FILE_ATTRIBUTE_ARCHIVE | FILE_FLAG_WRITE_THROUGH, NULL))){
      if(GetFileSizeEx(hDatei, &liBytes_File)){
        if(vstTabellen[stDSEinfugen.ucTabelle].ucAttribute & AT_CRYPT){
          VMBLOCK vbDatei_dbi = VMBlock(liBytes_File.LowPart);
          if(!LeseDatei(hDatei, vbDatei_dbi, liBytes_File.LowPart, 0, ucInfo)){

            VMBLOCK vbDatei_Crypt = nullptr;
            if(!DeCryptDatei(vbDatei_dbi, vbDatei_Crypt, liBytes_File)){
              VMFrei(vbDatei_dbi); if(vbDatei_Crypt) VMFrei(vbDatei_Crypt); ucInfo = DB_CRYPTFEHLER;
            }
            else{
              MemCopy(&vbDatei_Crypt[liBytes_File.LowPart - 4], vbBuffer, vstTabellen[stDSEinfugen.ucTabelle].ucSpalten * 4 + 4);
              liBytes_File.LowPart += vstTabellen[stDSEinfugen.ucTabelle].ucSpalten * 4;

              VMFrei(vbDatei_dbi); vbDatei_dbi = nullptr;
              if(!EnCryptDatei(vbDatei_Crypt, vbDatei_dbi, liBytes_File)){
                VMFrei(vbDatei_Crypt); if(vbDatei_dbi) VMFrei(vbDatei_dbi); ucInfo = DB_CRYPTFEHLER;
              }
              else SchreibeDatei(hDatei, vbDatei_dbi, liBytes_File.LowPart, 0, ucInfo);
            }
            VMFrei(vbDatei_Crypt);
          }
          VMFrei(vbDatei_dbi);
        }
        else SchreibeDatei(hDatei, vbBuffer, vstTabellen[stDSEinfugen.ucTabelle].ucSpalten * 4 + 4, liBytes_File.LowPart - 4, ucInfo);
        CloseHandle(hDatei); VMFrei(vbBuffer);
      }
      else ucInfo = DB_DATEIFEHLER;
    }
    else ucInfo = DB_DATEIFEHLER;

    if(ucInfo){
      if(hDatei != INVALID_HANDLE_VALUE) CloseHandle(hDatei);
      if(--cVersuche == 0){
        BYTE ucFehlercode = ucInfo; VMFrei(vbBuffer); vplLetztePositionTab[stDSEinfugen.ucTabelle] -= lDifferenz;
        DatenSatzRollback(stDSEinfugen, vstDBSatz, ucInfo);
        COStringA asEintrag(cDBEngine); asEintrag += "DatenSatzSchreibenEinfugen /Fehlerstelle: 7 - ";
        asEintrag += cKeinSchreibzugriff; asEintrag += vstTabellen[stDSEinfugen.ucTabelle].vbDateiName_dbi;
        FehlerEintrag(pBasisServer->asName, asEintrag.c_Str(), ucInfo); ucInfo = ucFehlercode; return ucInfo;
      }
      Sleep(1000);
    }
  }
  while(ucInfo);

  cVersuche = 4;
  do{
    vbBuffer = NULL; ucInfo = DB_KEINFEHLER;
    if(INVALID_HANDLE_VALUE != (hDatei = CreateFile(vstTabellen[stDSEinfugen.ucTabelle].vbDateiName_dbd, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING,
                                                    FILE_FLAG_OVERLAPPED | FILE_ATTRIBUTE_ARCHIVE | FILE_FLAG_WRITE_THROUGH, NULL))){
      vbBuffer = VMBlock(lDifferenz); lBufferPointer = 0;
      for(BYTE ucSpalte = 0; ucSpalte < vstTabellen[stDSEinfugen.ucTabelle].ucSpalten; ucSpalte++){
        MemCopy(&vbBuffer[lBufferPointer], vstDBSatz->vstDBFelder[ucSpalte].stFeld.vbWert, vstDBSatz->vstDBFelder[ucSpalte].stFeld.ulLange);
        lBufferPointer += vstDBSatz->vstDBFelder[ucSpalte].stFeld.ulLange;
      }

      if(GetFileSizeEx(hDatei, &liBytes_File)){
        if(vstTabellen[stDSEinfugen.ucTabelle].ucAttribute & AT_CRYPT){
          VMBLOCK vbDatei_dbd = VMBlock(liBytes_File.LowPart);
          if(!LeseDatei(hDatei, vbDatei_dbd, liBytes_File.LowPart, 0, ucInfo)){

            VMBLOCK vbDatei_Crypt = nullptr;
            if(!DeCryptDatei(vbDatei_dbd, vbDatei_Crypt, liBytes_File)){
              VMFrei(vbDatei_dbd); if(vbDatei_Crypt) VMFrei(vbDatei_Crypt); ucInfo = DB_CRYPTFEHLER;
            }
            else{
              VMFrei(vbDatei_dbd);
              vbDatei_dbd = VMBlock(liBytes_File.LowPart + lDifferenz);
              MemCopy(vbDatei_dbd, vbDatei_Crypt, liBytes_File.LowPart);
              MemCopy(&vbDatei_dbd[liBytes_File.LowPart], vbBuffer, lDifferenz);
              liBytes_File.LowPart += lDifferenz;

              VMFrei(vbDatei_Crypt); vbDatei_Crypt = nullptr;
              if(!EnCryptDatei(vbDatei_dbd, vbDatei_Crypt, liBytes_File)){
                VMFrei(vbDatei_dbd); if(vbDatei_Crypt) VMFrei(vbDatei_Crypt); ucInfo = DB_CRYPTFEHLER;
              }
              else SchreibeDatei(hDatei, vbDatei_Crypt, liBytes_File.LowPart, 0, ucInfo);
              VMFrei(vbDatei_Crypt);
            }
          }
          VMFrei(vbDatei_dbd);
        }
        else SchreibeDatei(hDatei, vbBuffer, lDifferenz, liBytes_File.LowPart, ucInfo);
        CloseHandle(hDatei); VMFrei(vbBuffer);
      }
    }
    else ucInfo = DB_DATEIFEHLER;

    if(ucInfo){
      if(hDatei != INVALID_HANDLE_VALUE) CloseHandle(hDatei);
      if(vbBuffer){ VMFrei(vbBuffer); vbBuffer = nullptr; }
      if(--cVersuche == 0){
        BYTE ucFehlercode = ucInfo;
        COStringA asEintrag(cDBEngine); asEintrag += "DatenSatzSchreibenEinfugen /Fehlerstelle: 8 - ";
        asEintrag += cKeinSchreibzugriff; asEintrag += vstTabellen[stDSEinfugen.ucTabelle].vbDateiName_dbd; FehlerEintrag(pBasisServer->asName, asEintrag.c_Str(), ucInfo);
        vplLetztePositionTab[stDSEinfugen.ucTabelle] -= lDifferenz;
        DatenSatzRollback(stDSEinfugen, vstDBSatz, ucInfo);

        VMBLOCK vbDatei_Crypt;
        if(INVALID_HANDLE_VALUE != (hDatei = CreateFile(vstTabellen[stDSEinfugen.ucTabelle].vbDateiName_dbi, GENERIC_READ, 0, NULL, OPEN_EXISTING,
                                                        FILE_FLAG_OVERLAPPED | FILE_ATTRIBUTE_ARCHIVE, NULL))){
          if(!GetFileSizeEx(hDatei, &liBytes_File)){
            ulBytes = liBytes_File.LowPart - vstTabellen[stDSEinfugen.ucTabelle].ucSpalten * 4;
            vbBuffer = VMBlock(ulBytes);

            if(vstTabellen[stDSEinfugen.ucTabelle].ucAttribute & AT_CRYPT){
              VMBLOCK vbDatei_dbi = VMBlock(liBytes_File.LowPart);
              if(!LeseDatei(hDatei, vbDatei_dbi, liBytes_File.LowPart, 0, ucInfo)){

                vbDatei_Crypt = nullptr;
                if(!DeCryptDatei(vbDatei_dbi, vbDatei_Crypt, liBytes_File)){
                  VMFrei(vbDatei_dbi); if(vbDatei_Crypt) VMFrei(vbDatei_Crypt); ucInfo = DB_CRYPTFEHLER;
                }
                else{
                  MemCopy(vbBuffer, vbDatei_Crypt, ulBytes);

                  VMFrei(vbDatei_dbi); vbDatei_dbi = nullptr;
                  if(!EnCryptDatei(vbDatei_Crypt, vbDatei_dbi, liBytes_File)){
                    VMFrei(vbDatei_dbi); if(vbDatei_Crypt) VMFrei(vbDatei_Crypt); ucInfo = DB_CRYPTFEHLER;
                  }
                  else{
                    CloseHandle(hDatei);
                    if(INVALID_HANDLE_VALUE != (hDatei = CreateFile(vstTabellen[stDSEinfugen.ucTabelle].vbDateiName_dbi, GENERIC_WRITE, 0, NULL, TRUNCATE_EXISTING,
                                                                    FILE_FLAG_OVERLAPPED | FILE_ATTRIBUTE_ARCHIVE | FILE_FLAG_WRITE_THROUGH, NULL))){
                      SchreibeDatei(hDatei, vbDatei_dbi, liBytes_File.LowPart, 0, ucInfo);
                      CloseHandle(hDatei);
                    }
                  }
                  VMFrei(vbDatei_Crypt);
                }
              }
              VMFrei(vbDatei_dbi);
            }
            else{
              if(!LeseDatei(hDatei, vbBuffer, ulBytes, 0, ucInfo)){
                CloseHandle(hDatei);
                if(INVALID_HANDLE_VALUE != (hDatei = CreateFile(vstTabellen[stDSEinfugen.ucTabelle].vbDateiName_dbi, GENERIC_WRITE, 0, NULL, TRUNCATE_EXISTING,
                                                                FILE_FLAG_OVERLAPPED | FILE_ATTRIBUTE_ARCHIVE | FILE_FLAG_WRITE_THROUGH, NULL))){
                  SchreibeDatei(hDatei, vbBuffer, ulBytes, 0, ucInfo);
                  CloseHandle(hDatei);
                }
              }
            }
            VMFrei(vbBuffer);
          }
        }
        else ucInfo = DB_DATEIFEHLER;

        if(ucInfo){
          asEintrag = cDBEngine; asEintrag += "DatenSatzSchreibenEinfugen /Fehlerstelle: 9 - Datei: ";
          asEintrag += vstTabellen[stDSEinfugen.ucTabelle].vbDateiName_dbi; asEintrag += " NICHT erfolgreich zurück gesetzt";
          FehlerEintrag(pBasisServer->asName, asEintrag.c_Str(), ucInfo); return ucInfo;
        }
        asEintrag = cDBEngine; asEintrag += "DatenSatzSchreibenEinfugen /Fehlerstelle: 10 - Datei: ";
        asEintrag += vstTabellen[stDSEinfugen.ucTabelle].vbDateiName_dbi; asEintrag += " erfolgreich zurück gesetzt";
        FehlerEintrag(pBasisServer->asName, asEintrag.c_Str(), ucInfo); ucInfo = ucFehlercode; return ucInfo;
      }
      Sleep(1000);
    }
  }
  while(ucInfo);

  void* pvDSEinfugen = vstTabellen[stDSEinfugen.ucTabelle].vlTabelle->Insert(stDSEinfugen.pvDatenSatz, stDSEinfugen.pvVorherigerDS, vstDBSatz);

  if(vstTabellen[stDSEinfugen.ucTabelle].ucWurzeln){
    if(vstTabellen[stDSEinfugen.ucTabelle].vlTabelle->Number() > 4){
      BYTE ucWurzel = 0, ucBSTSpalte = BSTSpalte(stDSEinfugen.ucTabelle, ucWurzel);
      if(!ucWurzel && !ucBSTSpalte){
        if(!stDSEinfugen.pvVorherigerDS || FeldVergleich(vstTabellen[stDSEinfugen.ucTabelle].vucStatusSpalten[ucBSTSpalte],
          ((STDBSatz*)vstTabellen[stDSEinfugen.ucTabelle].vlTabelle->Element(stDSEinfugen.pvVorherigerDS))->vstDBFelder[ucBSTSpalte].stFeld, stDSEinfugen.vpstFelder[ucBSTSpalte])){
          if(!stDSEinfugen.pvDatenSatz || FeldVergleich(vstTabellen[stDSEinfugen.ucTabelle].vucStatusSpalten[ucBSTSpalte],
            ((STDBSatz*)vstTabellen[stDSEinfugen.ucTabelle].vlTabelle->Element(stDSEinfugen.pvDatenSatz))->vstDBFelder[ucBSTSpalte].stFeld, stDSEinfugen.vpstFelder[ucBSTSpalte]))
            BSTAnfugen(stDSEinfugen.ucTabelle, ucBSTSpalte, vstTabellen[stDSEinfugen.ucTabelle].vpstWurzel[ucWurzel], pvDSEinfugen);
          else{
            STBaumKnoten* stBaumKnoten = (STBaumKnoten*)BSTSuchEinfugen(stDSEinfugen.ucTabelle, ucBSTSpalte, vstTabellen[stDSEinfugen.ucTabelle].vpstWurzel[ucWurzel],
              ((STDBSatz*)vstTabellen[stDSEinfugen.ucTabelle].vlTabelle->Element(stDSEinfugen.pvDatenSatz))->vstDBFelder[ucBSTSpalte].stFeld);
            stBaumKnoten->pvDatenSatz = pvDSEinfugen;
          }
        }
        ucWurzel++;
      }
      while(ucWurzel < vstTabellen[stDSEinfugen.ucTabelle].ucWurzeln){
        BSTAnfugen(stDSEinfugen.ucTabelle, BSTSpalte(stDSEinfugen.ucTabelle, ucWurzel), vstTabellen[stDSEinfugen.ucTabelle].vpstWurzel[ucWurzel], pvDSEinfugen);
        ucWurzel++;
      }
    }
    else if(vstTabellen[stDSEinfugen.ucTabelle].vlTabelle->Number() == 4){ for(BYTE ucWurzel = 0; ucWurzel < vstTabellen[stDSEinfugen.ucTabelle].ucWurzeln; ucWurzel++) BSTAusgleichen(stDSEinfugen.ucTabelle, ucWurzel); }
  }
  return ucInfo;
}
//------------------------------------------------------------------------------------------------------------------------------------------
#ifndef HCORE
void __vectorcall COBasisServer::DatensatzBackup(STDSEinfugen& stDSEinfugen, _Inout_ BYTE& ucInfo)
{
  BYTE ucByte = CS_DBDATENSATZEINFUGEN; ULONG ulByte; USHORT usByte; VMBLOCK vbTemp;
  VMBLOCK vbDSEinfugen = VMBlockS(vmServer, stDSEinfugen.ulBytes + 5);
  stDSEinfugen.ucBackup = 1;
  MemCopy(vbDSEinfugen, &stDSEinfugen.ulBytes, BY_ULONG); stDSEinfugen.ulBytes = BY_ULONG;
  MemCopy(&vbDSEinfugen[stDSEinfugen.ulBytes], &ucByte, BY_BYTE); stDSEinfugen.ulBytes++;
  MemCopy(&vbDSEinfugen[stDSEinfugen.ulBytes], &stDSEinfugen.ucBackup, BY_BYTE); stDSEinfugen.ulBytes++;
  MemCopy(&vbDSEinfugen[stDSEinfugen.ulBytes], &stDSEinfugen.ucTabelle, BY_BYTE); stDSEinfugen.ulBytes++;
  for(BYTE ucSpalte = 0; ucSpalte < vstTabellen[stDSEinfugen.ucTabelle].ucSpalten; ucSpalte++){
    switch(FeldTyp(vstTabellen[stDSEinfugen.ucTabelle].vucStatusSpalten[ucSpalte])){
      case FT_SHORTSTR: 
				ucByte = (BYTE)stDSEinfugen.vpstFelder[ucSpalte].ulLange; MemCopy(&vbDSEinfugen[stDSEinfugen.ulBytes], &ucByte, BY_BYTE); stDSEinfugen.ulBytes++;
        MemCopy(&vbDSEinfugen[stDSEinfugen.ulBytes], stDSEinfugen.vpstFelder[ucSpalte].vbWert, stDSEinfugen.vpstFelder[ucSpalte].ulLange);
        stDSEinfugen.ulBytes += stDSEinfugen.vpstFelder[ucSpalte].ulLange;
        break;
      case FT_MEMOSTR:
				usByte = (USHORT)stDSEinfugen.vpstFelder[ucSpalte].ulLange; MemCopy(&vbDSEinfugen[stDSEinfugen.ulBytes], &usByte, BY_USHORT); stDSEinfugen.ulBytes += BY_USHORT;
        MemCopy(&vbDSEinfugen[stDSEinfugen.ulBytes], stDSEinfugen.vpstFelder[ucSpalte].vbWert, stDSEinfugen.vpstFelder[ucSpalte].ulLange);
        stDSEinfugen.ulBytes += stDSEinfugen.vpstFelder[ucSpalte].ulLange;
        break;
      case FT_SMALLIMAGE: 
				if(!stDSEinfugen.vpstFelder[ucSpalte].ulLange){
					MemCopy(&vbDSEinfugen[stDSEinfugen.ulBytes], &stDSEinfugen.vpstFelder[ucSpalte].ulLange, BY_USHORT); stDSEinfugen.ulBytes += BY_USHORT;
				}
        else{
          //usByte = (USHORT)stDSEinfugen.vpstFelder[ucSpalte].ulLange + *(PUSHORT)stDSEinfugen.vpstFelder[ucSpalte].vbWert;
          //MemCopy(&vbDSEinfugen[stDSEinfugen.ulBytes], &usByte, BY_USHORT); stDSEinfugen.ulBytes += BY_USHORT;
          //MemCopy(&vbDSEinfugen[stDSEinfugen.ulBytes], stDSEinfugen.vpstFelder[ucSpalte].vbWert, usByte);
          //stDSEinfugen.ulBytes += usByte;
          MemCopy(&usByte, &stDSEinfugen.vpstFelder[ucSpalte].vbWert[4], BY_USHORT);
          usByte += (USHORT)stDSEinfugen.vpstFelder[ucSpalte].ulLange;
          MemCopy(&vbDSEinfugen[stDSEinfugen.ulBytes], &usByte, BY_USHORT); stDSEinfugen.ulBytes += BY_USHORT;
          MemCopy(&vbDSEinfugen[stDSEinfugen.ulBytes], &stDSEinfugen.vpstFelder[ucSpalte].vbWert[4], usByte);
          stDSEinfugen.ulBytes += usByte;

          vbTemp = VMBlock(*(PUSHORT)stDSEinfugen.vpstFelder[ucSpalte].vbWert);
          MemCopy(vbTemp, &stDSEinfugen.vpstFelder[ucSpalte].vbWert[4], *(PUSHORT)stDSEinfugen.vpstFelder[ucSpalte].vbWert);
          VMFrei(stDSEinfugen.vpstFelder[ucSpalte].vbWert);
          stDSEinfugen.vpstFelder[ucSpalte].vbWert = vbTemp;
        }
        break;
      case FT_VIDEO:
      case FT_AUDIO:
      case FT_DOCUMENT:
      case FT_BIGIMAGE:
      case FT_LONGSTR:
				if(!stDSEinfugen.vpstFelder[ucSpalte].ulLange){
					MemCopy(&vbDSEinfugen[stDSEinfugen.ulBytes], &stDSEinfugen.vpstFelder[ucSpalte].ulLange, BY_ULONG); stDSEinfugen.ulBytes += BY_ULONG; }
        else{
          MemCopy(&ulByte, &stDSEinfugen.vpstFelder[ucSpalte].vbWert[4], BY_ULONG);
          ulByte += stDSEinfugen.vpstFelder[ucSpalte].ulLange;
          MemCopy(&vbDSEinfugen[stDSEinfugen.ulBytes], &ulByte, BY_ULONG); stDSEinfugen.ulBytes += BY_ULONG;
          MemCopy(&vbDSEinfugen[stDSEinfugen.ulBytes], &stDSEinfugen.vpstFelder[ucSpalte].vbWert[4], ulByte);
          stDSEinfugen.ulBytes += ulByte;

          vbTemp = VMBlock(*(PULONG)stDSEinfugen.vpstFelder[ucSpalte].vbWert);
          MemCopy(vbTemp, &stDSEinfugen.vpstFelder[ucSpalte].vbWert[4], *(PULONG)stDSEinfugen.vpstFelder[ucSpalte].vbWert);
          VMFrei(stDSEinfugen.vpstFelder[ucSpalte].vbWert);
          stDSEinfugen.vpstFelder[ucSpalte].vbWert = vbTemp;

        } break;
      default:
				MemCopy(&vbDSEinfugen[stDSEinfugen.ulBytes], stDSEinfugen.vpstFelder[ucSpalte].vbWert, stDSEinfugen.vpstFelder[ucSpalte].ulLange);
        stDSEinfugen.ulBytes += stDSEinfugen.vpstFelder[ucSpalte].ulLange;
    }
  }
  if(!AnderungBackup(vbDSEinfugen)) AnderungRollback(stDSEinfugen, ucInfo);
  else stDSEinfugen.ucBackup = 0;
}
#endif
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::DatenSatzRollback(_In_ STDSEinfugen& stDSEinfugen, _In_ STDBSatz* pstDBSatz, _Inout_ BYTE& ucInfo)
{
  ULONG ulBytes; VMBLOCK vbExterneDatei; char cVersuche;
  for(BYTE ucSpalte = 0; ucSpalte < vstTabellen[stDSEinfugen.ucTabelle].ucSpalten; ucSpalte++){
    if(pstDBSatz->vstDBFelder[ucSpalte].stFeld.vbWert){
      switch(FeldTyp(vstTabellen[stDSEinfugen.ucTabelle].vucStatusSpalten[ucSpalte])){
        case FT_SMALLIMAGE:
					ulBytes = vasExternDateipfad->Length() + *(PBYTE)&pstDBSatz->vstDBFelder[ucSpalte].stFeld.vbWert[2] + 22;
          vbExterneDatei = VMBlock(ulBytes--); vbExterneDatei[ulBytes] = 0;
          MemCopy(vbExterneDatei, vasExternDateipfad->c_Str(), vasExternDateipfad->Length());
          MemCopy(&vbExterneDatei[vasExternDateipfad->Length()], &pstDBSatz->vstDBFelder[ucSpalte].stFeld.vbWert[3],
                  *(PBYTE)&pstDBSatz->vstDBFelder[ucSpalte].stFeld.vbWert[2] + 21);

          cVersuche = 4;
          do{
            if(!DeleteFile(vbExterneDatei)){
              ucInfo = DB_DATEIFEHLER;
              if(--cVersuche == 0){
                COStringA asEintrag(cDBEngine); asEintrag += "DatenSatzRollbackEinfugen /Fehlerstelle: 1 - ";
                asEintrag += cKeinLoschzugriff; asEintrag += vbExterneDatei; asEintrag += " - Manuelles löschen notwendig";
                FehlerEintrag(pBasisServer->asName, asEintrag.c_Str(), ucInfo); ucInfo = 0;
              }
              Sleep(1000);
            }
            else ucInfo = DB_KEINFEHLER;
          }
          while(ucInfo);
          VMFrei(vbExterneDatei); break;
        case FT_VIDEO:
        case FT_AUDIO:
        case FT_DOCUMENT:
        case FT_BIGIMAGE:
        case FT_LONGSTR:
					ulBytes = vasExternDateipfad->Length() + *(PBYTE)&pstDBSatz->vstDBFelder[ucSpalte].stFeld.vbWert[4] + 22;
          vbExterneDatei = VMBlock(ulBytes--); vbExterneDatei[ulBytes] = 0;
          MemCopy(vbExterneDatei, vasExternDateipfad->c_Str(), vasExternDateipfad->Length());
          MemCopy(&vbExterneDatei[vasExternDateipfad->Length()], &pstDBSatz->vstDBFelder[ucSpalte].stFeld.vbWert[5],
                  *(PBYTE)&pstDBSatz->vstDBFelder[ucSpalte].stFeld.vbWert[4] + 21);

          cVersuche = 4;
          do{
            if(!DeleteFile(vbExterneDatei)){
              ucInfo = DB_DATEIFEHLER;
              if(--cVersuche == 0){
                COStringA asEintrag(cDBEngine); asEintrag += "DatenSatzRollbackEinfugen /Fehlerstelle: 2 - ";
                asEintrag += cKeinLoschzugriff; asEintrag += vbExterneDatei; asEintrag += " - Manuelles löschen notwendig";
                FehlerEintrag(pBasisServer->asName, asEintrag.c_Str(), ucInfo); ucInfo = 0;
              }
              Sleep(1000);
            }
            else ucInfo = DB_KEINFEHLER;
          }
          while(ucInfo);
          VMFrei(vbExterneDatei);
          break;
      }
      VMFreiS(vmDBFelder, pstDBSatz->vstDBFelder[ucSpalte].stFeld.vbWert);
    }
  }
  VMFreiS(vmDBFelder, pstDBSatz->vstDBFelder); DeleteCriticalSection(&pstDBSatz->csDatensatz); VMFreiS(vmDBFelder, pstDBSatz);
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::AnderungRollback(_In_ STDSEinfugen& stDSEinfugen, _Inout_ BYTE& ucInfo)
{
  BYTE ucInfo_Rollback = ucInfo; ucInfo = DB_KEINFEHLER;
  STDSLoschen stDSLoschen; BYTE ucSpalte;
  stDSLoschen.ucTabelle = stDSEinfugen.ucTabelle; stDSLoschen.ucBackup = stDSEinfugen.ucBackup;
  stDSLoschen.ulBytes = 2; stDSLoschen.vpstDBRollbackFelder = nullptr;
  stDSLoschen.vpstFelder = (STFeld*)VMBlock(BY_STFeld * vstTabellen[stDSLoschen.ucTabelle].ucSpalten);
  for(ucSpalte = 0; ucSpalte < vstTabellen[stDSLoschen.ucTabelle].ucSpalten; ucSpalte++)
    ErstelleDatenFelder(vstTabellen[stDSLoschen.ucTabelle].vucStatusSpalten[ucSpalte], stDSLoschen.vpstFelder[ucSpalte].ulLange, stDSLoschen.vpstFelder[ucSpalte].vbWert);
  stDSLoschen.pvVorherigerDS = stDSEinfugen.pvVorherigerDS;
  if(stDSLoschen.pvVorherigerDS){
    vstTabellen[stDSEinfugen.ucTabelle].vlTabelle->NextElement(stDSEinfugen.pvVorherigerDS);
    stDSLoschen.pvDatenSatz = stDSEinfugen.pvVorherigerDS;
  }
  else stDSLoschen.pvDatenSatz = vstTabellen[stDSEinfugen.ucTabelle].vlTabelle->IteratorToBegin();

  for(ucSpalte = 0; ucSpalte < vstTabellen[stDSLoschen.ucTabelle].ucSpalten; ucSpalte++){
    switch(FeldTyp(vstTabellen[stDSLoschen.ucTabelle].vucStatusSpalten[ucSpalte])){
      case FT_SHORTSTR:
				stDSLoschen.vpstFelder[ucSpalte].ulLange = stDSEinfugen.vpstFelder[ucSpalte].ulLange; stDSLoschen.ulBytes++;
        stDSLoschen.vpstFelder[ucSpalte].vbWert = VMBlock(stDSLoschen.vpstFelder[ucSpalte].ulLange);
        MemCopy(stDSLoschen.vpstFelder[ucSpalte].vbWert, stDSEinfugen.vpstFelder[ucSpalte].vbWert, stDSLoschen.vpstFelder[ucSpalte].ulLange);
        stDSLoschen.ulBytes += stDSLoschen.vpstFelder[ucSpalte].ulLange;
        break;
      case FT_VIDEO:
      case FT_AUDIO:
      case FT_DOCUMENT:
      case FT_BIGIMAGE:
      case FT_LONGSTR:
      case FT_MEMOSTR:
      case FT_SMALLIMAGE: break;
      default:
				MemCopy(stDSLoschen.vpstFelder[ucSpalte].vbWert, stDSEinfugen.vpstFelder[ucSpalte].vbWert, stDSLoschen.vpstFelder[ucSpalte].ulLange);
        stDSLoschen.ulBytes += stDSLoschen.vpstFelder[ucSpalte].ulLange;
    }
  }
#ifndef _64bit
  stDSLoschen.vbWurzeln = (bool*)VMBlock(vstTabellen[stDSLoschen.ucTabelle].ucWurzeln * 4);
  stDSLoschen.vcKnoten = (char*)VMBlock(vstTabellen[stDSLoschen.ucTabelle].ucWurzeln * 4);
  stDSLoschen.vpstVorherigerKt = (STBaumKnoten**)VMBlock(vstTabellen[stDSLoschen.ucTabelle].ucWurzeln * 4);
#else
  stDSLoschen.vbWurzeln = (bool*)VMBlock(vstTabellen[stDSLoschen.ucTabelle].ucWurzeln * 8);
  stDSLoschen.vcKnoten = (char*)VMBlock(vstTabellen[stDSLoschen.ucTabelle].ucWurzeln * 8);
  stDSLoschen.vpstVorherigerKt = (STBaumKnoten**)VMBlock(vstTabellen[stDSLoschen.ucTabelle].ucWurzeln * 8);
#endif


  for(BYTE ucWurzel = 0; ucWurzel < vstTabellen[stDSLoschen.ucTabelle].ucWurzeln; ucWurzel++){
    stDSLoschen.vbWurzeln[ucWurzel] = BSTSuchLoschen(stDSLoschen.ucTabelle, BSTSpalte(stDSLoschen.ucTabelle, ucWurzel), stDSLoschen.vpstVorherigerKt[ucWurzel],
                                                     vstTabellen[stDSLoschen.ucTabelle].vpstWurzel[ucWurzel], stDSLoschen.vcKnoten[ucWurzel],
                                                     stDSLoschen.vpstFelder[BSTSpalte(stDSLoschen.ucTabelle, ucWurzel)]);
  }

  DatenSatzSchreiben(stDSLoschen, ucInfo);
#ifndef HCORE
  if(BDoppel && !stDSLoschen.ucBackup && !ucInfo) DatensatzBackup(stDSLoschen, ucInfo);
#endif
  FelderLoschen(stDSLoschen);
  ucInfo = ucInfo_Rollback;
}
//------------------------------------------------------------------------------------------------------------------------------------------