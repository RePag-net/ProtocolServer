/******************************************************************************
MIT License

Copyright(c) 2025 René Pagel

Filename: DSAndern.cpp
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
#include "DatenBank.h"
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::DBDatenSatzAndern(COProtokollServer* pRePagServer)
{
  if(pRePagServer->Empfangen()){
    if(!DatenSatzAndern(pRePagServer)) pRePagServer->SendeOK();
  }
	pRePagServer->Senden();
}
//------------------------------------------------------------------------------------------------------------------------------------------
unsigned char __vectorcall COBasisServer::DatenSatzAndern(COProtokoll* pProtokoll, unsigned long& ulBytes)
{
  STDSAndern stDSAndern; BYTE ucSpalte;
  pProtokoll->Lese(&stDSAndern.ucBackup, BY_BYTE);
  pProtokoll->Lese(&stDSAndern.ucTabelle, BY_BYTE);
  stDSAndern.ulBytes = 2; stDSAndern.bSortierAnderung = false; stDSAndern.pvDatenSatz = stDSAndern.pvEinfugenDS = stDSAndern.pvLoschenDS = nullptr;
  stDSAndern.vpstFelderAlt = (STFeld*)VMBlock(BY_STFeld * vstTabellen[stDSAndern.ucTabelle].ucSpalten);
  for(ucSpalte = 0; ucSpalte < vstTabellen[stDSAndern.ucTabelle].ucSpalten; ucSpalte++)
    ErstelleDatenFelder(vstTabellen[stDSAndern.ucTabelle].vucStatusSpalten[ucSpalte], stDSAndern.vpstFelderAlt[ucSpalte].ulLange, stDSAndern.vpstFelderAlt[ucSpalte].vbWert);

  stDSAndern.vpstFelder = (STFeld*)VMBlock(BY_STFeld * vstTabellen[stDSAndern.ucTabelle].ucSpalten);
  stDSAndern.vpstRollbackFelder = (STFeld*)VMBlockS(vmServer, BY_STFeld * vstTabellen[stDSAndern.ucTabelle].ucSpalten);
  for(ucSpalte = 0; ucSpalte < vstTabellen[stDSAndern.ucTabelle].ucSpalten; ucSpalte++){
    stDSAndern.vpstFelder[ucSpalte].vbWert = nullptr; stDSAndern.vpstRollbackFelder[ucSpalte].vbWert = nullptr;
  }

  for(ucSpalte = 0; ucSpalte < vstTabellen[stDSAndern.ucTabelle].ucSpalten; ucSpalte++){
    switch(FeldTyp(vstTabellen[stDSAndern.ucTabelle].vucStatusSpalten[ucSpalte])){
      case FT_SHORTSTR: 	pProtokoll->Lese(&stDSAndern.vpstFelderAlt[ucSpalte].ulLange, BY_BYTE); stDSAndern.ulBytes++;
                          stDSAndern.vpstFelderAlt[ucSpalte].vbWert = VMBlock(stDSAndern.vpstFelderAlt[ucSpalte].ulLange);
                          pProtokoll->Lese(stDSAndern.vpstFelderAlt[ucSpalte].vbWert, stDSAndern.vpstFelderAlt[ucSpalte].ulLange);
                          stDSAndern.ulBytes += stDSAndern.vpstFelderAlt[ucSpalte].ulLange;
                          break;
      case FT_VIDEO:
      case FT_AUDIO:
      case FT_DOCUMENT:
      case FT_BIGIMAGE:
      case FT_MEMOSTR:
      case FT_LONGSTR:
      case FT_SMALLIMAGE: break;
      default:    				pProtokoll->Lese(stDSAndern.vpstFelderAlt[ucSpalte].vbWert, stDSAndern.vpstFelderAlt[ucSpalte].ulLange);
                          stDSAndern.ulBytes += stDSAndern.vpstFelderAlt[ucSpalte].ulLange;
                          break;
    }
  }

  do{
    pProtokoll->Lese(&ucSpalte, BY_BYTE); stDSAndern.ulBytes++;
    if(vstTabellen[stDSAndern.ucTabelle].vucStatusSpalten[ucSpalte] > FT_SORTDOWN && !stDSAndern.bSortierAnderung) stDSAndern.bSortierAnderung = true;
    ErstelleDatenFelder(vstTabellen[stDSAndern.ucTabelle].vucStatusSpalten[ucSpalte], stDSAndern.vpstFelder[ucSpalte].ulLange, stDSAndern.vpstFelder[ucSpalte].vbWert);
    switch(FeldTyp(vstTabellen[stDSAndern.ucTabelle].vucStatusSpalten[ucSpalte])){
      case FT_SHORTSTR: 	pProtokoll->Lese(&stDSAndern.vpstFelder[ucSpalte].ulLange, BY_BYTE); stDSAndern.ulBytes++;
                          if(!stDSAndern.vpstFelder[ucSpalte].ulLange) stDSAndern.vpstFelder[ucSpalte].vbWert = VMBlock(BY_BYTE);
                          else{
                            stDSAndern.vpstFelder[ucSpalte].vbWert = VMBlock(stDSAndern.vpstFelder[ucSpalte].ulLange);
                            pProtokoll->Lese(stDSAndern.vpstFelder[ucSpalte].vbWert, stDSAndern.vpstFelder[ucSpalte].ulLange);
                            stDSAndern.ulBytes += stDSAndern.vpstFelder[ucSpalte].ulLange;
                          } break;
      case FT_MEMOSTR:		pProtokoll->Lese(&stDSAndern.vpstFelder[ucSpalte].ulLange, BY_USHORT); stDSAndern.ulBytes += BY_USHORT;
                          if(!stDSAndern.vpstFelder[ucSpalte].ulLange) stDSAndern.vpstFelder[ucSpalte].vbWert = VMBlock(BY_BYTE);
                          else{
                            stDSAndern.vpstFelder[ucSpalte].vbWert = VMBlock(stDSAndern.vpstFelder[ucSpalte].ulLange);
                            pProtokoll->Lese(stDSAndern.vpstFelder[ucSpalte].vbWert, stDSAndern.vpstFelder[ucSpalte].ulLange);
                            stDSAndern.ulBytes += stDSAndern.vpstFelder[ucSpalte].ulLange;
                          } break;
      case FT_SMALLIMAGE:	pProtokoll->Lese(&stDSAndern.vpstFelder[ucSpalte].ulLange, BY_USHORT); stDSAndern.ulBytes += BY_USHORT;
                          if(!stDSAndern.vpstFelder[ucSpalte].ulLange) stDSAndern.vpstFelder[ucSpalte].vbWert = VMBlock(BY_BYTE);
                          else{
                            stDSAndern.vpstFelder[ucSpalte].vbWert = VMBlock(stDSAndern.vpstFelder[ucSpalte].ulLange);
                            pProtokoll->Lese(stDSAndern.vpstFelder[ucSpalte].vbWert, stDSAndern.vpstFelder[ucSpalte].ulLange);
                            stDSAndern.ulBytes += stDSAndern.vpstFelder[ucSpalte].ulLange + 23;
                          } break;
      case FT_VIDEO:
      case FT_AUDIO:
      case FT_DOCUMENT:
      case FT_BIGIMAGE:
      case FT_LONGSTR:  	pProtokoll->Lese(&stDSAndern.vpstFelder[ucSpalte].ulLange, BY_ULONG); stDSAndern.ulBytes += BY_ULONG;
                          if(!stDSAndern.vpstFelder[ucSpalte].ulLange) stDSAndern.vpstFelder[ucSpalte].vbWert = VMBlock(BY_BYTE);
                          else{
                            stDSAndern.vpstFelder[ucSpalte].vbWert = VMBlock(stDSAndern.vpstFelder[ucSpalte].ulLange);
                            pProtokoll->Lese(stDSAndern.vpstFelder[ucSpalte].vbWert, stDSAndern.vpstFelder[ucSpalte].ulLange);
                            stDSAndern.ulBytes += stDSAndern.vpstFelder[ucSpalte].ulLange + 25;
                          } break;
      default:      			pProtokoll->Lese(stDSAndern.vpstFelder[ucSpalte].vbWert, stDSAndern.vpstFelder[ucSpalte].ulLange);
                          stDSAndern.ulBytes += stDSAndern.vpstFelder[ucSpalte].ulLange;
    }
  }
  while(stDSAndern.ulBytes < ulBytes);

  EnterCriticalSection(&vstTabellen[stDSAndern.ucTabelle].csTabelle);
  if(TabelleAndern(stDSAndern, ((COProtokollServer*)pProtokoll)->ucInfo)) FehlerEintrag(pBasisServer->asName, "DBEngine_DatenSatzAndern_1", pProtokoll->ucInfo);

  AnderungFreigeben(stDSAndern); return pProtokoll->ucInfo;
}
//------------------------------------------------------------------------------------------------------------------------------------------
unsigned char __vectorcall COBasisServer::DatenSatzAndern(COProtokollServer* pRePagServer)
{
  STDSAndern stDSAndern; BYTE ucSpalte;
  pRePagServer->Lese(&stDSAndern.ucBackup, BY_BYTE);
  pRePagServer->Lese(&stDSAndern.ucTabelle, BY_BYTE);
  stDSAndern.ulBytes = 2; stDSAndern.bSortierAnderung = false; stDSAndern.pvDatenSatz = stDSAndern.pvEinfugenDS = stDSAndern.pvLoschenDS = nullptr;
  stDSAndern.vpstFelderAlt = (STFeld*)VMBlock(BY_STFeld * vstTabellen[stDSAndern.ucTabelle].ucSpalten);
  for(ucSpalte = 0; ucSpalte < vstTabellen[stDSAndern.ucTabelle].ucSpalten; ucSpalte++)
    ErstelleDatenFelder(vstTabellen[stDSAndern.ucTabelle].vucStatusSpalten[ucSpalte], stDSAndern.vpstFelderAlt[ucSpalte].ulLange, stDSAndern.vpstFelderAlt[ucSpalte].vbWert);

  stDSAndern.vpstFelder = (STFeld*)VMBlock(BY_STFeld * vstTabellen[stDSAndern.ucTabelle].ucSpalten);
  stDSAndern.vpstRollbackFelder = (STFeld*)VMBlockS(vmServer, BY_STFeld * vstTabellen[stDSAndern.ucTabelle].ucSpalten);
  for(ucSpalte = 0; ucSpalte < vstTabellen[stDSAndern.ucTabelle].ucSpalten; ucSpalte++){
    stDSAndern.vpstFelder[ucSpalte].vbWert = nullptr; stDSAndern.vpstRollbackFelder[ucSpalte].vbWert = nullptr;
  }

  for(ucSpalte = 0; ucSpalte < vstTabellen[stDSAndern.ucTabelle].ucSpalten; ucSpalte++){
    switch(FeldTyp(vstTabellen[stDSAndern.ucTabelle].vucStatusSpalten[ucSpalte])){
      case FT_SHORTSTR: 	pRePagServer->Lese(&stDSAndern.vpstFelderAlt[ucSpalte].ulLange, BY_BYTE); stDSAndern.ulBytes++;
                          stDSAndern.vpstFelderAlt[ucSpalte].vbWert = VMBlock(stDSAndern.vpstFelderAlt[ucSpalte].ulLange);
                          pRePagServer->Lese(stDSAndern.vpstFelderAlt[ucSpalte].vbWert, stDSAndern.vpstFelderAlt[ucSpalte].ulLange);
                          stDSAndern.ulBytes += stDSAndern.vpstFelderAlt[ucSpalte].ulLange;
                          break;
      case FT_VIDEO:
      case FT_AUDIO:
      case FT_DOCUMENT:
      case FT_BIGIMAGE:
      case FT_MEMOSTR:
      case FT_LONGSTR:
      case FT_SMALLIMAGE: break;
      default:    				pRePagServer->Lese(stDSAndern.vpstFelderAlt[ucSpalte].vbWert, stDSAndern.vpstFelderAlt[ucSpalte].ulLange);
                          stDSAndern.ulBytes += stDSAndern.vpstFelderAlt[ucSpalte].ulLange;
                          break;
    }
  }

  do{
    pRePagServer->Lese(&ucSpalte, BY_BYTE); stDSAndern.ulBytes++;
    if(vstTabellen[stDSAndern.ucTabelle].vucStatusSpalten[ucSpalte] > FT_SORTDOWN && !stDSAndern.bSortierAnderung) stDSAndern.bSortierAnderung = true;
    ErstelleDatenFelder(vstTabellen[stDSAndern.ucTabelle].vucStatusSpalten[ucSpalte], stDSAndern.vpstFelder[ucSpalte].ulLange, stDSAndern.vpstFelder[ucSpalte].vbWert);
    switch(FeldTyp(vstTabellen[stDSAndern.ucTabelle].vucStatusSpalten[ucSpalte])){
      case FT_SHORTSTR:		pRePagServer->Lese(&stDSAndern.vpstFelder[ucSpalte].ulLange, BY_BYTE); stDSAndern.ulBytes++;
                          if(!stDSAndern.vpstFelder[ucSpalte].ulLange) stDSAndern.vpstFelder[ucSpalte].vbWert = VMBlock(BY_BYTE);
                          else{
                          stDSAndern.vpstFelder[ucSpalte].vbWert = VMBlock(stDSAndern.vpstFelder[ucSpalte].ulLange);
                          pRePagServer->Lese(stDSAndern.vpstFelder[ucSpalte].vbWert, stDSAndern.vpstFelder[ucSpalte].ulLange);
                          stDSAndern.ulBytes += stDSAndern.vpstFelder[ucSpalte].ulLange;
                          } break;
      case FT_MEMOSTR:		pRePagServer->Lese(&stDSAndern.vpstFelder[ucSpalte].ulLange, BY_USHORT); stDSAndern.ulBytes += BY_USHORT;
                          if(!stDSAndern.vpstFelder[ucSpalte].ulLange) stDSAndern.vpstFelder[ucSpalte].vbWert = VMBlock(BY_BYTE);
                          else{
                            stDSAndern.vpstFelder[ucSpalte].vbWert = VMBlock(stDSAndern.vpstFelder[ucSpalte].ulLange);
                            pRePagServer->Lese(stDSAndern.vpstFelder[ucSpalte].vbWert, stDSAndern.vpstFelder[ucSpalte].ulLange);
                            stDSAndern.ulBytes += stDSAndern.vpstFelder[ucSpalte].ulLange;
                          }	break;
      case FT_SMALLIMAGE:	pRePagServer->Lese(&stDSAndern.vpstFelder[ucSpalte].ulLange, BY_USHORT); stDSAndern.ulBytes += BY_USHORT;
                          if(!stDSAndern.vpstFelder[ucSpalte].ulLange) stDSAndern.vpstFelder[ucSpalte].vbWert = VMBlock(BY_BYTE);
                          else{
                            stDSAndern.vpstFelder[ucSpalte].vbWert = VMBlock(stDSAndern.vpstFelder[ucSpalte].ulLange);
                            pRePagServer->Lese(stDSAndern.vpstFelder[ucSpalte].vbWert, stDSAndern.vpstFelder[ucSpalte].ulLange);
                            stDSAndern.ulBytes += stDSAndern.vpstFelder[ucSpalte].ulLange + 23;
                          } break;
      case FT_VIDEO:
      case FT_AUDIO:
      case FT_DOCUMENT:
      case FT_BIGIMAGE:
      case FT_LONGSTR:  	pRePagServer->Lese(&stDSAndern.vpstFelder[ucSpalte].ulLange, BY_ULONG); stDSAndern.ulBytes += BY_ULONG;
                          if(!stDSAndern.vpstFelder[ucSpalte].ulLange) stDSAndern.vpstFelder[ucSpalte].vbWert = VMBlock(BY_BYTE);
                          else{
                            stDSAndern.vpstFelder[ucSpalte].vbWert = VMBlock(stDSAndern.vpstFelder[ucSpalte].ulLange);
                            pRePagServer->Lese(stDSAndern.vpstFelder[ucSpalte].vbWert, stDSAndern.vpstFelder[ucSpalte].ulLange);
                            stDSAndern.ulBytes += stDSAndern.vpstFelder[ucSpalte].ulLange + 25;
                          } break;
      default:    				pRePagServer->Lese(stDSAndern.vpstFelder[ucSpalte].vbWert, stDSAndern.vpstFelder[ucSpalte].ulLange);
                          stDSAndern.ulBytes += stDSAndern.vpstFelder[ucSpalte].ulLange;
    }
  }
  while(pRePagServer->ulBytes);

  EnterCriticalSection(&vstTabellen[stDSAndern.ucTabelle].csTabelle);
  if(TabelleAndern(stDSAndern, pRePagServer->ucInfo)) FehlerEintrag(pBasisServer->asName, "DBEngine_DatenSatzAndern", pRePagServer->ucInfo);

  AnderungFreigeben(stDSAndern); return pRePagServer->ucInfo;
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::FelderErstellen(STDSAndern& stDSAndern)
{
  stDSAndern.ulBytes = 2; stDSAndern.ulBytesAlt = 0; stDSAndern.bSortierAnderung = false; stDSAndern.ucBackup = 0;
  stDSAndern.pvDatenSatz = stDSAndern.pvEinfugenDS = stDSAndern.pvLoschenDS = nullptr;
  BYTE ucSpalte;
  stDSAndern.vpstFelderAlt = (STFeld*)VMBlock(BY_STFeld * vstTabellen[stDSAndern.ucTabelle].ucSpalten);
  for(ucSpalte = 0; ucSpalte < vstTabellen[stDSAndern.ucTabelle].ucSpalten; ucSpalte++)
    ErstelleDatenFelder(vstTabellen[stDSAndern.ucTabelle].vucStatusSpalten[ucSpalte], stDSAndern.vpstFelderAlt[ucSpalte].ulLange, stDSAndern.vpstFelderAlt[ucSpalte].vbWert);

  stDSAndern.vpstFelder = (STFeld*)VMBlock(BY_STFeld * vstTabellen[stDSAndern.ucTabelle].ucSpalten);
  stDSAndern.vpstRollbackFelder = (STFeld*)VMBlockS(vmServer, BY_STFeld * vstTabellen[stDSAndern.ucTabelle].ucSpalten);
  for(ucSpalte = 0; ucSpalte < vstTabellen[stDSAndern.ucTabelle].ucSpalten; ucSpalte++){
    stDSAndern.vpstFelder[ucSpalte].vbWert = nullptr; stDSAndern.vpstRollbackFelder[ucSpalte].vbWert = nullptr;
  }
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::FelderErstellen_DSErhalten(STDSAndern& stDSAndern)
{
  stDSAndern.ulBytes = 2; stDSAndern.ulBytesAlt = 0; stDSAndern.bSortierAnderung = false; stDSAndern.ucBackup = 0;
  BYTE ucSpalte;
  stDSAndern.vpstFelderAlt = (STFeld*)VMBlock(BY_STFeld * vstTabellen[stDSAndern.ucTabelle].ucSpalten);
  for(ucSpalte = 0; ucSpalte < vstTabellen[stDSAndern.ucTabelle].ucSpalten; ucSpalte++)
    ErstelleDatenFelder(vstTabellen[stDSAndern.ucTabelle].vucStatusSpalten[ucSpalte], stDSAndern.vpstFelderAlt[ucSpalte].ulLange, stDSAndern.vpstFelderAlt[ucSpalte].vbWert);

  stDSAndern.vpstFelder = (STFeld*)VMBlock(BY_STFeld * vstTabellen[stDSAndern.ucTabelle].ucSpalten);
  stDSAndern.vpstRollbackFelder = (STFeld*)VMBlockS(vmServer, BY_STFeld * vstTabellen[stDSAndern.ucTabelle].ucSpalten);
  for(ucSpalte = 0; ucSpalte < vstTabellen[stDSAndern.ucTabelle].ucSpalten; ucSpalte++){
    stDSAndern.vpstFelder[ucSpalte].vbWert = nullptr; stDSAndern.vpstRollbackFelder[ucSpalte].vbWert = nullptr;
  }
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::FelderLoschen(STDSAndern& stDSAndern)
{
  BYTE ucSpalte;
  if(stDSAndern.vpstFelderAlt){
    for(ucSpalte = 0; ucSpalte < vstTabellen[stDSAndern.ucTabelle].ucSpalten; ucSpalte++){
      if(stDSAndern.vpstFelderAlt[ucSpalte].vbWert) VMFrei(stDSAndern.vpstFelderAlt[ucSpalte].vbWert);
    }
    VMFrei(stDSAndern.vpstFelderAlt);
  }
  if(stDSAndern.vpstFelder){
    for(ucSpalte = 0; ucSpalte < vstTabellen[stDSAndern.ucTabelle].ucSpalten; ucSpalte++){
      if(stDSAndern.vpstFelder[ucSpalte].vbWert) VMFrei(stDSAndern.vpstFelder[ucSpalte].vbWert);
    }
    VMFrei(stDSAndern.vpstFelder);
  }
  if(stDSAndern.vpstRollbackFelder){
    for(ucSpalte = 0; ucSpalte < vstTabellen[stDSAndern.ucTabelle].ucSpalten; ucSpalte++){
      if(stDSAndern.vpstRollbackFelder[ucSpalte].vbWert) VMFreiS(vmServer, stDSAndern.vpstRollbackFelder[ucSpalte].vbWert);
    }
    VMFreiS(vmServer, stDSAndern.vpstRollbackFelder);
  }
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::FeldAndern(STDSAndern& stDSAndern, BYTE ucSpalte, COProtokollServer* pRePagServer)
{
  if(vstTabellen[stDSAndern.ucTabelle].vucStatusSpalten[ucSpalte] > FT_SORTDOWN && !stDSAndern.bSortierAnderung) stDSAndern.bSortierAnderung = true;
  switch(FeldTyp(vstTabellen[stDSAndern.ucTabelle].vucStatusSpalten[ucSpalte])){
    case FT_SHORTSTR:
			pRePagServer->Lese(&stDSAndern.vpstFelder[ucSpalte].ulLange, BY_BYTE);
      if(!stDSAndern.vpstFelder[ucSpalte].ulLange && _Datenfeld_Andern.ulLange){
        stDSAndern.ulBytes += 2; stDSAndern.vpstFelder[ucSpalte].vbWert = VMBlock(BY_BYTE);
      }
      else if(stDSAndern.vpstFelder[ucSpalte].ulLange){
        stDSAndern.vpstFelder[ucSpalte].vbWert = VMBlock(stDSAndern.vpstFelder[ucSpalte].ulLange);
        pRePagServer->Lese(stDSAndern.vpstFelder[ucSpalte].vbWert, stDSAndern.vpstFelder[ucSpalte].ulLange);
        if(!FeldVergleich(FT_SHORTSTR, stDSAndern.vpstFelder[ucSpalte], stDSAndern.vpstFelderAlt[ucSpalte])){
          VMFrei(stDSAndern.vpstFelder[ucSpalte].vbWert); stDSAndern.vpstFelder[ucSpalte].vbWert = nullptr;
        }
        else stDSAndern.ulBytes += stDSAndern.vpstFelder[ucSpalte].ulLange + 2;
      } break;
    case FT_MEMOSTR:
			pRePagServer->Lese(&stDSAndern.vpstFelder[ucSpalte].ulLange, BY_USHORT);
      if(!stDSAndern.vpstFelder[ucSpalte].ulLange && _Datenfeld_Andern.ulLange){
        stDSAndern.ulBytes += 3; stDSAndern.vpstFelder[ucSpalte].vbWert = VMBlock(BY_BYTE);
      }
      else if(stDSAndern.vpstFelder[ucSpalte].ulLange){
        stDSAndern.vpstFelder[ucSpalte].vbWert = VMBlock(stDSAndern.vpstFelder[ucSpalte].ulLange);
        pRePagServer->Lese(stDSAndern.vpstFelder[ucSpalte].vbWert, stDSAndern.vpstFelder[ucSpalte].ulLange);
        stDSAndern.ulBytes += stDSAndern.vpstFelder[ucSpalte].ulLange + 3;
      } break;
    case FT_SMALLIMAGE:
			pRePagServer->Lese(&stDSAndern.vpstFelder[ucSpalte].ulLange, BY_USHORT);
      if(!stDSAndern.vpstFelder[ucSpalte].ulLange && _Datenfeld_Andern.ulLange){
        stDSAndern.ulBytes += 3; stDSAndern.vpstFelder[ucSpalte].vbWert = VMBlock(BY_BYTE);
      }
      else if(stDSAndern.vpstFelder[ucSpalte].ulLange){
        stDSAndern.vpstFelder[ucSpalte].vbWert = VMBlock(stDSAndern.vpstFelder[ucSpalte].ulLange);
        pRePagServer->Lese(stDSAndern.vpstFelder[ucSpalte].vbWert, stDSAndern.vpstFelder[ucSpalte].ulLange);
        stDSAndern.ulBytes += stDSAndern.vpstFelder[ucSpalte].ulLange + 26;
      } break;
    case FT_VIDEO:
    case FT_AUDIO:
    case FT_DOCUMENT:
    case FT_BIGIMAGE:
    case FT_LONGSTR:
			pRePagServer->Lese(&stDSAndern.vpstFelder[ucSpalte].ulLange, BY_ULONG);
      if(!stDSAndern.vpstFelder[ucSpalte].ulLange && _Datenfeld_Andern.ulLange){
        stDSAndern.ulBytes += 5; stDSAndern.vpstFelder[ucSpalte].vbWert = VMBlock(BY_BYTE);
      }
      else if(stDSAndern.vpstFelder[ucSpalte].ulLange){
        stDSAndern.vpstFelder[ucSpalte].vbWert = VMBlock(stDSAndern.vpstFelder[ucSpalte].ulLange);
        pRePagServer->Lese(stDSAndern.vpstFelder[ucSpalte].vbWert, stDSAndern.vpstFelder[ucSpalte].ulLange);
        stDSAndern.ulBytes += stDSAndern.vpstFelder[ucSpalte].ulLange + 28;
      } break;
    default:
			stDSAndern.vpstFelder[ucSpalte].ulLange = _Datenfeld_Andern.ulLange;
      stDSAndern.vpstFelder[ucSpalte].vbWert = VMBlock(stDSAndern.vpstFelder[ucSpalte].ulLange);
      pRePagServer->Lese(stDSAndern.vpstFelder[ucSpalte].vbWert, stDSAndern.vpstFelder[ucSpalte].ulLange);
      if(!FeldVergleich(vstTabellen[stDSAndern.ucTabelle].vucStatusSpalten[ucSpalte], stDSAndern.vpstFelder[ucSpalte], stDSAndern.vpstFelderAlt[ucSpalte])){
        VMFrei(stDSAndern.vpstFelder[ucSpalte].vbWert); stDSAndern.vpstFelder[ucSpalte].vbWert = nullptr;
      }
      else stDSAndern.ulBytes += stDSAndern.vpstFelder[ucSpalte].ulLange + 1;
  }
}
//------------------------------------------------------------------------------------------------------------------------------------------
unsigned char __vectorcall COBasisServer::TabelleAndern(_In_ STDSAndern& stDSAndern, _Out_ BYTE& ucInfo)
{
  if(stDSAndern.ulBytes == 2) return ucInfo;
  if(!stDSAndern.bSortierAnderung){
    for(BYTE ucSpalte = 0; ucSpalte <= vstTabellen[stDSAndern.ucTabelle].ucLetztesSortierFeld; ucSpalte++){
      if(stDSAndern.vpstFelder[ucSpalte].vbWert){ stDSAndern.bSortierAnderung = true; break; }
    }
  }
  if(stDSAndern.pvDatenSatz){
    if(!stDSAndern.ulBytesAlt){ if(DSAlteFeldWerte(stDSAndern, ucInfo)) return ucInfo; }
    stDSAndern.ulBytes += stDSAndern.ulBytesAlt;
    if(!stDSAndern.bSortierAnderung){
      if(DatenSatzSchreiben(stDSAndern, ucInfo)) return ucInfo;
#ifndef HCORE
      if(BDoppel && !stDSAndern.ucBackup) DatensatzBackup(stDSAndern, ucInfo);
#endif
      return ucInfo;
    }
  }

  if(stDSAndern.bSortierAnderung){
    STDBFeld* vpstDBNeueSortierFelder = (STDBFeld*)VMBlock(BY_STDBFeld * vstTabellen[stDSAndern.ucTabelle].ucSpalten);
    for(BYTE ucSpalte = 0; ucSpalte <= vstTabellen[stDSAndern.ucTabelle].ucLetztesSortierFeld; ucSpalte++){
      if(stDSAndern.vpstFelder[ucSpalte].vbWert){
        vpstDBNeueSortierFelder[ucSpalte].stFeld.ulLange = stDSAndern.vpstFelder[ucSpalte].ulLange;
        vpstDBNeueSortierFelder[ucSpalte].stFeld.vbWert = VMBlock(stDSAndern.vpstFelder[ucSpalte].ulLange);
        MemCopy(vpstDBNeueSortierFelder[ucSpalte].stFeld.vbWert, stDSAndern.vpstFelder[ucSpalte].vbWert, stDSAndern.vpstFelder[ucSpalte].ulLange);
      }
      else{
        vpstDBNeueSortierFelder[ucSpalte].stFeld.ulLange = stDSAndern.vpstFelderAlt[ucSpalte].ulLange;
        vpstDBNeueSortierFelder[ucSpalte].stFeld.vbWert = VMBlock(stDSAndern.vpstFelderAlt[ucSpalte].ulLange);
        MemCopy(vpstDBNeueSortierFelder[ucSpalte].stFeld.vbWert, stDSAndern.vpstFelderAlt[ucSpalte].vbWert, stDSAndern.vpstFelderAlt[ucSpalte].ulLange);
      }
    }

    bool bEinfugenDS = false, bLoschenDS = false; char cVergleich;
    void* pvDatensatz = vstTabellen[stDSAndern.ucTabelle].vlTabelle->IteratorToBegin();
    while(pvDatensatz){
      if(!bEinfugenDS){
        for(BYTE ucSpalte_Einfugen = 0; ucSpalte_Einfugen <= vstTabellen[stDSAndern.ucTabelle].ucLetztesSortierFeld; ucSpalte_Einfugen++){
          cVergleich = FeldVergleich(vstTabellen[stDSAndern.ucTabelle].vucStatusSpalten[ucSpalte_Einfugen],
            ((STDBSatz*)vstTabellen[stDSAndern.ucTabelle].vlTabelle->Element(pvDatensatz))->vstDBFelder[ucSpalte_Einfugen].stFeld, vpstDBNeueSortierFelder[ucSpalte_Einfugen].stFeld);
          if(cVergleich < 0) break;
          if(cVergleich > 0){ bEinfugenDS = true; if(!bLoschenDS){ stDSAndern.pvLoschenDS = stDSAndern.pvEinfugenDS; } break; }
        }
      }

      if(!bLoschenDS){
        BYTE ucSpalte_Loschen = 0;
        for(; ucSpalte_Loschen <= vstTabellen[stDSAndern.ucTabelle].ucLetztesSortierFeld; ucSpalte_Loschen++){
          if(FeldVergleich(vstTabellen[stDSAndern.ucTabelle].vucStatusSpalten[ucSpalte_Loschen],
            ((STDBSatz*)vstTabellen[stDSAndern.ucTabelle].vlTabelle->Element(pvDatensatz))->vstDBFelder[ucSpalte_Loschen].stFeld, stDSAndern.vpstFelderAlt[ucSpalte_Loschen])) break;

          if(ucSpalte_Loschen == vstTabellen[stDSAndern.ucTabelle].ucLetztesSortierFeld){
            if(++ucSpalte_Loschen == vstTabellen[stDSAndern.ucTabelle].ucSpalten){
              bLoschenDS = true; stDSAndern.pvLoschenDS = stDSAndern.pvEinfugenDS; stDSAndern.pvDatenSatz = pvDatensatz;
            }
            for(; ucSpalte_Loschen < vstTabellen[stDSAndern.ucTabelle].ucSpalten; ucSpalte_Loschen++){
              switch(FeldTyp(vstTabellen[stDSAndern.ucTabelle].vucStatusSpalten[ucSpalte_Loschen])){
                case FT_VIDEO:
                case FT_AUDIO:
                case FT_DOCUMENT:
                case FT_BIGIMAGE:
                case FT_MEMOSTR:
                case FT_LONGSTR:
                case FT_SMALLIMAGE: cVergleich = 0; break;
                default:
									if(!((STDBSatz*)vstTabellen[stDSAndern.ucTabelle].vlTabelle->Element(pvDatensatz))->vstDBFelder[ucSpalte_Loschen].stFeld.vbWert){
										LeseFeld(stDSAndern.ucTabelle, pvDatensatz, ucSpalte_Loschen, ucInfo);
										((STDBSatz*)vstTabellen[stDSAndern.ucTabelle].vlTabelle->Element(pvDatensatz))->vstDBFelder[ucSpalte_Loschen].ucTTL = DB_STDTTL;
									}
                  cVergleich = FeldVergleich(vstTabellen[stDSAndern.ucTabelle].vucStatusSpalten[ucSpalte_Loschen],
                    ((STDBSatz*)vstTabellen[stDSAndern.ucTabelle].vlTabelle->Element(pvDatensatz))->vstDBFelder[ucSpalte_Loschen].stFeld, stDSAndern.vpstFelderAlt[ucSpalte_Loschen]);
              }
              if(!cVergleich){
                if(ucSpalte_Loschen == vstTabellen[stDSAndern.ucTabelle].ucSpalten - 1){
                  bLoschenDS = true; if(!bEinfugenDS){ stDSAndern.pvLoschenDS = stDSAndern.pvEinfugenDS; } stDSAndern.pvDatenSatz = pvDatensatz;
                }
              }
              else break;
            }
          }
        }
      }
      if(!bEinfugenDS) vstTabellen[stDSAndern.ucTabelle].vlTabelle->NextElement(pvDatensatz, stDSAndern.pvEinfugenDS);
      else if(!bLoschenDS) vstTabellen[stDSAndern.ucTabelle].vlTabelle->NextElement(pvDatensatz, stDSAndern.pvLoschenDS);
      else break;
    }

    for(BYTE ucSpalte = 0; ucSpalte <= vstTabellen[stDSAndern.ucTabelle].ucLetztesSortierFeld; ucSpalte++) VMFreiS(vpstDBNeueSortierFelder[ucSpalte].stFeld.vbWert);
    VMFreiS(vpstDBNeueSortierFelder);

    if(!stDSAndern.pvDatenSatz){ ucInfo = DB_GEANDERTEDATEN; return ucInfo; }
    if(vstTabellen[stDSAndern.ucTabelle].ucWurzeln){
#ifndef _64bit
      stDSAndern.vbWurzeln = (bool*)VMBlock(vstTabellen[stDSAndern.ucTabelle].ucWurzeln * 4);
      stDSAndern.vcKnoten = (char*)VMBlock(vstTabellen[stDSAndern.ucTabelle].ucWurzeln * 4);
      stDSAndern.vpstVorherigerKt = (STBaumKnoten**)VMBlock(vstTabellen[stDSAndern.ucTabelle].ucWurzeln * 4);
#else
      stDSAndern.vbWurzeln = (bool*)VMBlock(vstTabellen[stDSAndern.ucTabelle].ucWurzeln * 8);
      stDSAndern.vcKnoten = (char*)VMBlock(vstTabellen[stDSAndern.ucTabelle].ucWurzeln * 8);
      stDSAndern.vpstVorherigerKt = (STBaumKnoten**)VMBlock(vstTabellen[stDSAndern.ucTabelle].ucWurzeln * 8);
#endif
      for(BYTE ucWurzel = 0; ucWurzel < vstTabellen[stDSAndern.ucTabelle].ucWurzeln; ucWurzel++){
        stDSAndern.vbWurzeln[ucWurzel] = BSTSuchLoschen(stDSAndern.ucTabelle, BSTSpalte(stDSAndern.ucTabelle, ucWurzel), stDSAndern.vpstVorherigerKt[ucWurzel],
                                                        vstTabellen[stDSAndern.ucTabelle].vpstWurzel[ucWurzel], stDSAndern.vcKnoten[ucWurzel],
                                                        stDSAndern.vpstFelderAlt[BSTSpalte(stDSAndern.ucTabelle, ucWurzel)]);
      }
    }

    if(DatenSatzSchreiben(stDSAndern, ucInfo)) return ucInfo;
#ifndef HCORE
    if(BDoppel && !stDSAndern.ucBackup) DatensatzBackup(stDSAndern, ucInfo);
#endif
    return ucInfo;
  }
  else{
    BYTE ucSpalte; char cVergleich;
    if(vstTabellen[stDSAndern.ucTabelle].ucWurzeln && vstTabellen[stDSAndern.ucTabelle].vlTabelle->Number() > 3)
      stDSAndern.pvDatenSatz = BSTSuche(stDSAndern.ucTabelle, BSTSpalte(stDSAndern.ucTabelle, 0), vstTabellen[stDSAndern.ucTabelle].vpstWurzel[0],
                                        stDSAndern.vpstFelderAlt[BSTSpalte(stDSAndern.ucTabelle, 0)]);
    else stDSAndern.pvDatenSatz = vstTabellen[stDSAndern.ucTabelle].vlTabelle->IteratorToBegin();
    while(stDSAndern.pvDatenSatz){
      for(ucSpalte = 0; ucSpalte <= vstTabellen[stDSAndern.ucTabelle].ucLetztesSortierFeld; ucSpalte++){
        cVergleich = FeldVergleich(vstTabellen[stDSAndern.ucTabelle].vucStatusSpalten[ucSpalte], _Datenfeld_Andern, stDSAndern.vpstFelderAlt[ucSpalte]);
        if(cVergleich < 0) break;
        if(cVergleich > 0){ ucInfo = DB_GEANDERTEDATEN; return ucInfo; }

        if(ucSpalte == vstTabellen[stDSAndern.ucTabelle].ucLetztesSortierFeld){
          if(++ucSpalte == vstTabellen[stDSAndern.ucTabelle].ucSpalten){
            if(DatenSatzSchreiben(stDSAndern, ucInfo)) return ucInfo;
#ifndef HCORE
            if(BDoppel && !stDSAndern.ucBackup) DatensatzBackup(stDSAndern, ucInfo);
#endif
            return ucInfo;
          }
          for(; ucSpalte < vstTabellen[stDSAndern.ucTabelle].ucSpalten; ucSpalte++){
            switch(FeldTyp(vstTabellen[stDSAndern.ucTabelle].vucStatusSpalten[ucSpalte])){
              case FT_VIDEO:
              case FT_AUDIO:
              case FT_DOCUMENT:
              case FT_BIGIMAGE:
              case FT_MEMOSTR:
              case FT_LONGSTR:
              case FT_SMALLIMAGE: cVergleich = 0; break;
              default:
								if(!_Datenfeld_Andern.vbWert){
									LeseFeld(stDSAndern.ucTabelle, stDSAndern.pvDatenSatz, ucSpalte, ucInfo);
									_Datensatz_Andern->vstDBFelder[ucSpalte].ucTTL = DB_STDTTL;
								}
                cVergleich = FeldVergleich(vstTabellen[stDSAndern.ucTabelle].vucStatusSpalten[ucSpalte], _Datenfeld_Andern, stDSAndern.vpstFelderAlt[ucSpalte]);
            }
            if(!cVergleich){
              if(ucSpalte == vstTabellen[stDSAndern.ucTabelle].ucSpalten - 1){
                if(DatenSatzSchreiben(stDSAndern, ucInfo)) return ucInfo;
#ifndef HCORE
                if(BDoppel && !stDSAndern.ucBackup) DatensatzBackup(stDSAndern, ucInfo);
#endif
                return ucInfo;
              }
            }
            else break;
          }
        }
      }
      vstTabellen[stDSAndern.ucTabelle].vlTabelle->NextElement(stDSAndern.pvDatenSatz, stDSAndern.pvLoschenDS);
    }
    ucInfo = DB_GEANDERTEDATEN; return ucInfo;
  }
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::PositionAndern(unsigned char& ucTabelle, unsigned long ulDSNummer, long& lDifferenz, long& lBufferPointer, char* pcBuffer)
{
  void* pvDatenSatz = vstTabellen[ucTabelle].vlTabelle->IteratorToBegin();
  USHORT usDSIndexBytes = vstTabellen[ucTabelle].ucSpalten * 4;
  if(pcBuffer){
    long lBufferPointer_1;
    while(pvDatenSatz){
      if(((STDBSatz*)vstTabellen[ucTabelle].vlTabelle->Element(pvDatenSatz))->ulNummer > ulDSNummer){
        lBufferPointer_1 = lBufferPointer + ((((STDBSatz*)vstTabellen[ucTabelle].vlTabelle->Element(pvDatenSatz))->ulNummer - ulDSNummer - 1) * usDSIndexBytes);
        for(BYTE ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++){
          ((STDBSatz*)vstTabellen[ucTabelle].vlTabelle->Element(pvDatenSatz))->vstDBFelder[ucSpalte].lPosition += lDifferenz;
          MemCopy(&pcBuffer[lBufferPointer_1], &((STDBSatz*)vstTabellen[ucTabelle].vlTabelle->Element(pvDatenSatz))->vstDBFelder[ucSpalte].lPosition, BY_LONG);
          lBufferPointer_1 += 4;
        }
        vstTabellen[ucTabelle].vlTabelle->NextElement(pvDatenSatz);
      }
      else vstTabellen[ucTabelle].vlTabelle->NextElement(pvDatenSatz);
    }
    vplLetztePositionTab[ucTabelle] += lDifferenz;
    MemCopy(&pcBuffer[lBufferPointer + ((vstTabellen[ucTabelle].vlTabelle->Number() - ulDSNummer) * usDSIndexBytes)], &vplLetztePositionTab[ucTabelle], BY_LONG);
  }
  else{
    while(pvDatenSatz){
      if(((STDBSatz*)vstTabellen[ucTabelle].vlTabelle->Element(pvDatenSatz))->ulNummer > ulDSNummer){
        for(BYTE ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++)
          ((STDBSatz*)vstTabellen[ucTabelle].vlTabelle->Element(pvDatenSatz))->vstDBFelder[ucSpalte].lPosition += lDifferenz;
        vstTabellen[ucTabelle].vlTabelle->NextElement(pvDatenSatz);
      }
      else vstTabellen[ucTabelle].vlTabelle->NextElement(pvDatenSatz);
    }
    vplLetztePositionTab[ucTabelle] += lDifferenz;
  }
}
//------------------------------------------------------------------------------------------------------------------------------------------
unsigned char __vectorcall COBasisServer::DatenSatzSchreiben(_In_ STDSAndern& stDSAndern, _Inout_ BYTE& ucInfo)
{
  VMBLOCK vbDatenDatei = nullptr, vbExterneDatei = nullptr, vbIndexDatei = nullptr; ULONG ulBytes, ulBytes_Datendatei;
  long lAnfang, lIndexPointer, lIndexPosition = 0, lAnfangNachster = 0, lSumDifferenz = 0, lIndexPointerNeu = 0;
  BYTE ucFeldtyp; HANDLE hDatei; char cVersuche, cVergleich = 0; LARGE_INTEGER liBytes_File;

  for(BYTE ucSpalte = 0; ucSpalte < vstTabellen[stDSAndern.ucTabelle].ucSpalten; ucSpalte++){
    lAnfangNachster += _Datenfeld_Andern.ulLange;
    if(vbDatenDatei) lIndexPointerNeu += 4;
    if(stDSAndern.vpstFelder[ucSpalte].vbWert){
      ucFeldtyp = FeldTyp(vstTabellen[stDSAndern.ucTabelle].vucStatusSpalten[ucSpalte]);
      if(_Datensatz_Andern->vstDBFelder[ucSpalte].ucTTL + DB_STDTTL <= 0xFF) _Datensatz_Andern->vstDBFelder[ucSpalte].ucTTL += DB_STDTTL;
      stDSAndern.vpstRollbackFelder[ucSpalte].ulLange = _Datenfeld_Andern.ulLange;
      if(!_Datenfeld_Andern.ulLange) stDSAndern.vpstRollbackFelder[ucSpalte].vbWert = VMBlockS(vmServer, BY_BYTE);
      else{
        switch(ucFeldtyp){
          case FT_VIDEO:
          case FT_AUDIO:
          case FT_DOCUMENT:
          case FT_BIGIMAGE:
          case FT_LONGSTR:
						if(!_Datenfeld_Andern.vbWert){
							_Datensatz_Andern->vstDBFelder[ucSpalte].lPosition -= lSumDifferenz;
							if(LeseFeldDatei(stDSAndern.ucTabelle, stDSAndern.pvDatenSatz, ucSpalte, ucInfo)) break;
							_Datensatz_Andern->vstDBFelder[ucSpalte].lPosition += lSumDifferenz;
							_Datensatz_Andern->vstDBFelder[ucSpalte].ucTTL = 1;
						}
            stDSAndern.vpstRollbackFelder[ucSpalte].vbWert = VMBlockS(vmServer, _Datenfeld_Andern.ulLange + *(PULONG)_Datenfeld_Andern.vbWert);
            MemCopy(stDSAndern.vpstRollbackFelder[ucSpalte].vbWert, _Datenfeld_Andern.vbWert, _Datenfeld_Andern.ulLange + *(PULONG)_Datenfeld_Andern.vbWert);
            break;
          case FT_SMALLIMAGE: 
						if(!_Datenfeld_Andern.vbWert){
							_Datensatz_Andern->vstDBFelder[ucSpalte].lPosition -= lSumDifferenz;
							if(LeseFeldDatei(stDSAndern.ucTabelle, stDSAndern.pvDatenSatz, ucSpalte, ucInfo)) break;
							_Datensatz_Andern->vstDBFelder[ucSpalte].lPosition += lSumDifferenz;
							_Datensatz_Andern->vstDBFelder[ucSpalte].ucTTL = 1;
						}
            stDSAndern.vpstRollbackFelder[ucSpalte].vbWert = VMBlockS(vmServer, _Datenfeld_Andern.ulLange + *(PUSHORT)_Datenfeld_Andern.vbWert);
            MemCopy(stDSAndern.vpstRollbackFelder[ucSpalte].vbWert, _Datenfeld_Andern.vbWert, _Datenfeld_Andern.ulLange + *(PUSHORT)_Datenfeld_Andern.vbWert);
            break;
          default:
						if(!_Datenfeld_Andern.vbWert){
							_Datensatz_Andern->vstDBFelder[ucSpalte].lPosition -= lSumDifferenz;
							if(LeseFeld(stDSAndern.ucTabelle, stDSAndern.pvDatenSatz, ucSpalte, ucInfo)) break;
							_Datensatz_Andern->vstDBFelder[ucSpalte].lPosition += lSumDifferenz;
							_Datensatz_Andern->vstDBFelder[ucSpalte].ucTTL = 1;
						}
            stDSAndern.vpstRollbackFelder[ucSpalte].vbWert = VMBlockS(vmServer, _Datenfeld_Andern.ulLange);
            MemCopy(stDSAndern.vpstRollbackFelder[ucSpalte].vbWert, _Datenfeld_Andern.vbWert, _Datenfeld_Andern.ulLange);
        }
        if(ucInfo){ FehlerEintrag(pBasisServer->asName, "DBEngine_DatenSatzSchreibenAndern /Fehlerstelle: 1", ucInfo); return ucInfo; }
      }

      if(ucFeldtyp == FT_SMALLIMAGE || ucFeldtyp == FT_BIGIMAGE || ucFeldtyp == FT_LONGSTR || ucFeldtyp == FT_DOCUMENT
         || ucFeldtyp == FT_AUDIO || ucFeldtyp == FT_VIDEO){
        if(!_Datenfeld_Andern.ulLange){
          COStringA* vasBilddatei = COStringAV();
          if(!stDSAndern.ucBackup){
            VMBLOCK vbEndung;
            ulBytes = *(PBYTE)stDSAndern.vpstFelder[ucSpalte].vbWert + 1;
            vbEndung = VMBlock(ulBytes); vbEndung[*(PBYTE)stDSAndern.vpstFelder[ucSpalte].vbWert] = 0;
            MemCopy(vbEndung, &stDSAndern.vpstFelder[ucSpalte].vbWert[1], *(PBYTE)stDSAndern.vpstFelder[ucSpalte].vbWert);

            FILETIME ftDatei; char c11Zahl[11];
            GetSystemTimeAsFileTime(&ftDatei);
            *vasBilddatei = ULONGtoCHAR(c11Zahl, ftDatei.dwHighDateTime);
            *vasBilddatei += ULONGtoCHAR(c11Zahl, ftDatei.dwLowDateTime);
            *vasBilddatei += ULONGtoCHAR(c11Zahl, ZufallZahl(10, 99));
            if(vasBilddatei->Length() > 20) vasBilddatei->Delete(21, vasBilddatei->Length() - 20);
            while(vasBilddatei->Length() < 20) *vasBilddatei += ULONGtoCHAR(c11Zahl, ZufallZahl(0, 9));
            *vasBilddatei += "."; *vasBilddatei += vbEndung; VMFrei(vbEndung);

            ulBytes = stDSAndern.vpstFelder[ucSpalte].ulLange - *(PBYTE)stDSAndern.vpstFelder[ucSpalte].vbWert - 1;

            (ucFeldtyp == FT_SMALLIMAGE ? stDSAndern.vpstFelder[ucSpalte].ulLange = *(PBYTE)stDSAndern.vpstFelder[ucSpalte].vbWert + 24
             : stDSAndern.vpstFelder[ucSpalte].ulLange = *(PBYTE)stDSAndern.vpstFelder[ucSpalte].vbWert + 26);
          }
          else{
            if(ucFeldtyp == FT_SMALLIMAGE){
              vasBilddatei->SetLength(*(PBYTE)&stDSAndern.vpstFelder[ucSpalte].vbWert[2] + 21);
              MemCopy(vasBilddatei->c_Str(), &stDSAndern.vpstFelder[ucSpalte].vbWert[3], vasBilddatei->Length());

              ulBytes = *(PUSHORT)stDSAndern.vpstFelder[ucSpalte].vbWert;
              stDSAndern.vpstFelder[ucSpalte].ulLange = *(PBYTE)&stDSAndern.vpstFelder[ucSpalte].vbWert[2] + 24;
            }
            else{
              vasBilddatei->SetLength(*(PBYTE)&stDSAndern.vpstFelder[ucSpalte].vbWert[4] + 21);
              MemCopy(vasBilddatei->c_Str(), &stDSAndern.vpstFelder[ucSpalte].vbWert[5], vasBilddatei->Length());

              ulBytes = *(PULONG)stDSAndern.vpstFelder[ucSpalte].vbWert;
              stDSAndern.vpstFelder[ucSpalte].ulLange = *(PBYTE)&stDSAndern.vpstFelder[ucSpalte].vbWert[4] + 26;
            }
          }

          vbExterneDatei = VMBlock(21);
          MemCopy(vbExterneDatei, vasBilddatei->c_Str(), 21);
          vasBilddatei->Insert(vasExternDateipfad, 0);

          cVersuche = 4;
          do{
            ucInfo = DB_KEINFEHLER;
            if(INVALID_HANDLE_VALUE != (hDatei = CreateFile(vasBilddatei->c_Str(), GENERIC_WRITE, 0, NULL, CREATE_NEW,
                                                            FILE_FLAG_OVERLAPPED | FILE_ATTRIBUTE_ARCHIVE | FILE_FLAG_WRITE_THROUGH, NULL))){
              if(stDSAndern.ucBackup)	SchreibeDatei(hDatei, &stDSAndern.vpstFelder[ucSpalte].vbWert[stDSAndern.vpstFelder[ucSpalte].ulLange], ulBytes, 0, ucInfo);
              else SchreibeDatei(hDatei, &stDSAndern.vpstFelder[ucSpalte].vbWert[*(PBYTE)stDSAndern.vpstFelder[ucSpalte].vbWert + 1], ulBytes, 0, ucInfo);
              CloseHandle(hDatei);
            }
            else ucInfo = DB_DATEIFEHLER;

            if(ucInfo){
              if(hDatei != INVALID_HANDLE_VALUE) CloseHandle(hDatei);
              if(--cVersuche == 0){
                COStringA asEintrag(cDBEngine); asEintrag += "DatenSatzSchreibenAndern /Fehlerstelle: 2 - ";
                asEintrag += cKeinSchreibzugriff; asEintrag += *vasBilddatei; FehlerEintrag(pBasisServer->asName, asEintrag.c_Str(), ucInfo);
                VMFrei(vbExterneDatei); VMFreiV(vasBilddatei); return ucInfo;
              }
              Sleep(1000);
            }
          }
          while(ucInfo);
          VMFreiV(vasBilddatei);
        }
        else if(!stDSAndern.vpstFelder[ucSpalte].ulLange){
          ulBytes = vasExternDateipfad->Length() + 22;
          (ucFeldtyp == FT_SMALLIMAGE ? ulBytes += *(PBYTE)&_Datenfeld_Andern.vbWert[2] : ulBytes += *(PBYTE)&_Datenfeld_Andern.vbWert[4]);

          vbExterneDatei = VMBlock(ulBytes--); vbExterneDatei[ulBytes] = 0;
          MemCopy(vbExterneDatei, vasExternDateipfad->c_Str(), vasExternDateipfad->Length());
          (ucFeldtyp == FT_SMALLIMAGE ? MemCopy(&vbExterneDatei[vasExternDateipfad->Length()], &_Datenfeld_Andern.vbWert[3], *(PBYTE)&_Datenfeld_Andern.vbWert[2] + 21)
           : MemCopy(&vbExterneDatei[vasExternDateipfad->Length()], &_Datenfeld_Andern.vbWert[5], *(PBYTE)&_Datenfeld_Andern.vbWert[4] + 21));

          cVersuche = 4;
          do{
            if(!DeleteFile(vbExterneDatei)){
              ucInfo = DB_DATEIFEHLER;
              if(--cVersuche == 0){
                COStringA asEintrag(cDBEngine); asEintrag += "DatenSatzSchreibenAndern /Fehlerstelle: 3 - ";
                asEintrag += cKeinLoschzugriff; asEintrag += vbExterneDatei; FehlerEintrag(pBasisServer->asName, asEintrag.c_Str(), ucInfo); VMFrei(vbExterneDatei);
                return ucInfo;
              }
              Sleep(1000);
            }
            else ucInfo = DB_KEINFEHLER;
          }
          while(ucInfo);
          VMFrei(vbExterneDatei); vbExterneDatei = nullptr;
        }
        else{
          if(!stDSAndern.ucBackup){
            ulBytes = vasExternDateipfad->Length() + *(PBYTE)stDSAndern.vpstFelder[ucSpalte].vbWert + 22;

            vbExterneDatei = VMBlock(ulBytes--); vbExterneDatei[ulBytes] = 0;
            (ucFeldtyp == FT_SMALLIMAGE ? MemCopy(&vbExterneDatei[vasExternDateipfad->Length()], &_Datenfeld_Andern.vbWert[3], 21)
             : MemCopy(&vbExterneDatei[vasExternDateipfad->Length()], &_Datenfeld_Andern.vbWert[5], 21));
            MemCopy(&vbExterneDatei[ulBytes - *(PBYTE)stDSAndern.vpstFelder[ucSpalte].vbWert], &stDSAndern.vpstFelder[ucSpalte].vbWert[1],
                    *(PBYTE)stDSAndern.vpstFelder[ucSpalte].vbWert);

            ulBytes = stDSAndern.vpstFelder[ucSpalte].ulLange - *(PBYTE)stDSAndern.vpstFelder[ucSpalte].vbWert - 1;

            (ucFeldtyp == FT_SMALLIMAGE ? stDSAndern.vpstFelder[ucSpalte].ulLange = *(PBYTE)stDSAndern.vpstFelder[ucSpalte].vbWert + 24
             : stDSAndern.vpstFelder[ucSpalte].ulLange = *(PBYTE)stDSAndern.vpstFelder[ucSpalte].vbWert + 26);
          }
          else{
            (ucFeldtyp == FT_SMALLIMAGE ? ulBytes = vasExternDateipfad->Length() + *(PBYTE)&stDSAndern.vpstFelder[ucSpalte].vbWert[2] + 22
             : ulBytes = vasExternDateipfad->Length() + *(PBYTE)&stDSAndern.vpstFelder[ucSpalte].vbWert[4] + 22);

            vbExterneDatei = VMBlock(ulBytes--); vbExterneDatei[ulBytes] = 0;
            if(ucFeldtyp == FT_SMALLIMAGE){
              MemCopy(&vbExterneDatei[vasExternDateipfad->Length()], &stDSAndern.vpstFelder[ucSpalte].vbWert[3], *(PBYTE)&stDSAndern.vpstFelder[ucSpalte].vbWert[2] + 21);
              ulBytes = *(PUSHORT)stDSAndern.vpstFelder[ucSpalte].vbWert;
            }
            else{
              MemCopy(&vbExterneDatei[vasExternDateipfad->Length()], &_Datenfeld_Andern.vbWert[5], *(PBYTE)&stDSAndern.vpstFelder[ucSpalte].vbWert[4] + 21);
              ulBytes = *(PULONG)stDSAndern.vpstFelder[ucSpalte].vbWert;
            }
            stDSAndern.vpstFelder[ucSpalte].ulLange -= ulBytes;
          }

          MemCopy(vbExterneDatei, vasExternDateipfad->c_Str(), vasExternDateipfad->Length());

          cVersuche = 4;
          do{
            ucInfo = DB_KEINFEHLER;
            if(INVALID_HANDLE_VALUE != (hDatei = CreateFile(vbExterneDatei, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
                                                            FILE_FLAG_OVERLAPPED | FILE_ATTRIBUTE_ARCHIVE | FILE_FLAG_WRITE_THROUGH, NULL))){
              if(!stDSAndern.ucBackup) SchreibeDatei(hDatei, &stDSAndern.vpstFelder[ucSpalte].vbWert[*(PBYTE)stDSAndern.vpstFelder[ucSpalte].vbWert + 1],
                                                     ulBytes, 0, ucInfo);

              else SchreibeDatei(hDatei, &stDSAndern.vpstFelder[ucSpalte].vbWert[stDSAndern.vpstFelder[ucSpalte].ulLange], ulBytes, 0, ucInfo);
              CloseHandle(hDatei);
            }
            else ucInfo = DB_DATEIFEHLER;

            if(ucInfo){
              if(hDatei != INVALID_HANDLE_VALUE) CloseHandle(hDatei);
              if(--cVersuche == 0){
                COStringA asEintrag(cDBEngine); asEintrag += "DatenSatzSchreibenAndern /Fehlerstelle: 4 - ";
                asEintrag += cKeinSchreibzugriff; asEintrag += vbExterneDatei; FehlerEintrag(pBasisServer->asName, asEintrag.c_Str(), ucInfo); VMFrei(vbExterneDatei);
                return ucInfo;
              }
              Sleep(1000);
            }
          }
          while(ucInfo);
          VMFrei(vbExterneDatei); vbExterneDatei = NULL;

          VMBLOCK vbEndung_alt, vbEndung_neu; ULONG ulBytes_1;
          if(ucFeldtyp == FT_SMALLIMAGE){
            vbEndung_alt = VMBlock(*(PBYTE)&_Datenfeld_Andern.vbWert[2] + 1); vbEndung_alt[*(PBYTE)&_Datenfeld_Andern.vbWert[2]] = 0;
            MemCopy(vbEndung_alt, &_Datenfeld_Andern.vbWert[_Datenfeld_Andern.ulLange - *(PBYTE)&_Datenfeld_Andern.vbWert[2]], *(PBYTE)&_Datenfeld_Andern.vbWert[2]);
            if(!stDSAndern.ucBackup){
              ulBytes_1 = *(PBYTE)stDSAndern.vpstFelder[ucSpalte].vbWert;
              vbEndung_neu = VMBlock(ulBytes_1 + 1); vbEndung_neu[ulBytes_1] = 0;
              MemCopy(vbEndung_neu, &stDSAndern.vpstFelder[ucSpalte].vbWert[1], ulBytes_1);
            }
            else{
              ulBytes_1 = *(PBYTE)&stDSAndern.vpstFelder[ucSpalte].vbWert[2];
              vbEndung_neu = VMBlock(ulBytes_1 + 1); vbEndung_neu[ulBytes_1] = 0;
              MemCopy(vbEndung_neu, &stDSAndern.vpstFelder[ucSpalte].vbWert[stDSAndern.vpstFelder[ucSpalte].ulLange - ulBytes_1], ulBytes_1);
            }

            cVergleich = StrCompare(vbEndung_alt, *(PBYTE)&_Datenfeld_Andern.vbWert[2], vbEndung_neu, ulBytes_1);
            if(cVergleich){
              ulBytes_1 = vasExternDateipfad->Length() + 22 + *(PBYTE)&_Datenfeld_Andern.vbWert[2];

              vbExterneDatei = VMBlock(ulBytes_1--);
              vbExterneDatei[ulBytes_1] = 0;
              MemCopy(vbExterneDatei, vasExternDateipfad->c_Str(), vasExternDateipfad->Length());
              MemCopy(&vbExterneDatei[vasExternDateipfad->Length()], &_Datenfeld_Andern.vbWert[3], *(PBYTE)&_Datenfeld_Andern.vbWert[2] + 21);

              cVersuche = 4;
              do{
                if(!DeleteFile(vbExterneDatei)){
                  ucInfo = DB_DATEIFEHLER;
                  if(--cVersuche == 0){
                    COStringA asEintrag(cDBEngine); asEintrag += "DatenSatzSchreibenAndern /Fehlerstelle: 5 - ";
                    asEintrag += cKeinLoschzugriff; asEintrag += vbExterneDatei; asEintrag += " - Manuelles löschen erforderlich";
                    FehlerEintrag(pBasisServer->asName, asEintrag.c_Str(), ucInfo); ucInfo = 0;
                  }
                  Sleep(1000);
                }
                else ucInfo = DB_KEINFEHLER;
              }
              while(ucInfo);
              VMFrei(vbExterneDatei); vbExterneDatei = nullptr;
            }
            VMFrei(vbEndung_alt); VMFrei(vbEndung_neu);

            if(!stDSAndern.ucBackup) MemCopy(&_Datenfeld_Andern.vbWert[24], &stDSAndern.vpstFelder[ucSpalte].vbWert[1], *(PBYTE)stDSAndern.vpstFelder[ucSpalte].vbWert);
            else MemCopy(&_Datenfeld_Andern.vbWert[24],
                         &stDSAndern.vpstFelder[ucSpalte].vbWert[stDSAndern.vpstFelder[ucSpalte].ulLange - *(PBYTE)&stDSAndern.vpstFelder[ucSpalte].vbWert[2]],
                         *(PBYTE)&stDSAndern.vpstFelder[ucSpalte].vbWert[2]);
          }
          else{
            vbEndung_alt = VMBlock(*(PBYTE)&_Datenfeld_Andern.vbWert[4] + 1); vbEndung_alt[*(PBYTE)&_Datenfeld_Andern.vbWert[4]] = 0;
            MemCopy(vbEndung_alt, &_Datenfeld_Andern.vbWert[_Datenfeld_Andern.ulLange - *(PBYTE)&_Datenfeld_Andern.vbWert[4]], *(PBYTE)&_Datenfeld_Andern.vbWert[4]);
            if(!stDSAndern.ucBackup){
              ulBytes_1 = *(PBYTE)stDSAndern.vpstFelder[ucSpalte].vbWert;
              vbEndung_neu = VMBlock(ulBytes_1 + 1); vbEndung_neu[ulBytes_1] = 0;
              MemCopy(vbEndung_neu, &stDSAndern.vpstFelder[ucSpalte].vbWert[1], ulBytes_1);
            }
            else{
              ulBytes_1 = *(PBYTE)&stDSAndern.vpstFelder[ucSpalte].vbWert[4];
              vbEndung_neu = VMBlock(ulBytes_1 + 1); vbEndung_neu[ulBytes_1] = 0;
              MemCopy(vbEndung_neu, &stDSAndern.vpstFelder[ucSpalte].vbWert[stDSAndern.vpstFelder[ucSpalte].ulLange - ulBytes_1], ulBytes_1);
            }

            cVergleich = StrCompare(vbEndung_alt, *(PBYTE)&_Datenfeld_Andern.vbWert[4], vbEndung_neu, ulBytes_1);
            if(cVergleich){
              ulBytes_1 = vasExternDateipfad->Length() + 22 + *(PBYTE)&_Datenfeld_Andern.vbWert[4];

              vbExterneDatei = VMBlock(ulBytes_1--);
              vbExterneDatei[ulBytes_1] = 0;
              MemCopy(vbExterneDatei, vasExternDateipfad->c_Str(), vasExternDateipfad->Length());
              MemCopy(&vbExterneDatei[vasExternDateipfad->Length()], &_Datenfeld_Andern.vbWert[5], *(PBYTE)&_Datenfeld_Andern.vbWert[4] + 21);

              cVersuche = 4;
              do{
                if(!DeleteFile(vbExterneDatei)){
                  ucInfo = DB_DATEIFEHLER;
                  if(--cVersuche == 0){
                    COStringA asEintrag(cDBEngine); asEintrag += "DatenSatzSchreibenAndern /Fehlerstelle: 6 - ";
                    asEintrag += cKeinLoschzugriff; asEintrag += vbExterneDatei; asEintrag += vbExterneDatei; asEintrag += " - Manuelles löschen erforderlich";
                    FehlerEintrag(pBasisServer->asName, asEintrag.c_Str(), ucInfo); ucInfo = 0;
                  }
                  Sleep(1000);
                }
                else ucInfo = DB_KEINFEHLER;
              }
              while(ucInfo);
              VMFrei(vbExterneDatei); vbExterneDatei = nullptr;
            }
            VMFrei(vbEndung_alt); VMFrei(vbEndung_neu);

            if(!stDSAndern.ucBackup)
              MemCopy(&_Datenfeld_Andern.vbWert[26], &stDSAndern.vpstFelder[ucSpalte].vbWert[1], *(PBYTE)stDSAndern.vpstFelder[ucSpalte].vbWert);
            else MemCopy(&_Datenfeld_Andern.vbWert[26],
                         &stDSAndern.vpstFelder[ucSpalte].vbWert[stDSAndern.vpstFelder[ucSpalte].ulLange - *(PBYTE)&stDSAndern.vpstFelder[ucSpalte].vbWert[4]],
                         *(PBYTE)&stDSAndern.vpstFelder[ucSpalte].vbWert[4]);
          }
        }
      }
      VMBLOCK vbNeuerWert = nullptr;
      if(_Datenfeld_Andern.ulLange == stDSAndern.vpstFelder[ucSpalte].ulLange && !vbDatenDatei){
        switch(ucFeldtyp){
          case FT_SMALLIMAGE:
						if(*(PUSHORT)_Datenfeld_Andern.vbWert == (USHORT)ulBytes){
							if(!stDSAndern.ucBackup)
								MemCopy(&_Datenfeld_Andern.vbWert[stDSAndern.vpstFelder[ucSpalte].ulLange],
												&stDSAndern.vpstFelder[ucSpalte].vbWert[*(PBYTE)stDSAndern.vpstFelder[ucSpalte].vbWert + 1], ulBytes);
							else
								MemCopy(&_Datenfeld_Andern.vbWert[stDSAndern.vpstFelder[ucSpalte].ulLange],
												&stDSAndern.vpstFelder[ucSpalte].vbWert[stDSAndern.vpstFelder[ucSpalte].ulLange], ulBytes);
						}
            else{
              vbNeuerWert = VMBlock(vmDBFelder, stDSAndern.vpstFelder[ucSpalte].ulLange + ulBytes);
              MemCopy(vbNeuerWert, _Datenfeld_Andern.vbWert, stDSAndern.vpstFelder[ucSpalte].ulLange);
              MemCopy(vbNeuerWert, &ulBytes, BY_USHORT);
              if(!stDSAndern.ucBackup)
                MemCopy(&vbNeuerWert[stDSAndern.vpstFelder[ucSpalte].ulLange],
                        &stDSAndern.vpstFelder[ucSpalte].vbWert[*(PBYTE)stDSAndern.vpstFelder[ucSpalte].vbWert + 1], ulBytes);
              else
                MemCopy(&vbNeuerWert[stDSAndern.vpstFelder[ucSpalte].ulLange],
                        &stDSAndern.vpstFelder[ucSpalte].vbWert[stDSAndern.vpstFelder[ucSpalte].ulLange], ulBytes);
              VMFrei(vmDBFelder, _Datenfeld_Andern.vbWert);
              _Datenfeld_Andern.vbWert = vbNeuerWert;
            }
            if(!stDSAndern.ucBackup){
              VMFrei(stDSAndern.vpstFelder[ucSpalte].vbWert);
              stDSAndern.vpstFelder[ucSpalte].vbWert = VMBlock(stDSAndern.vpstFelder[ucSpalte].ulLange + ulBytes);
              MemCopy(stDSAndern.vpstFelder[ucSpalte].vbWert, _Datenfeld_Andern.vbWert, stDSAndern.vpstFelder[ucSpalte].ulLange + ulBytes);
            } break;
          case FT_VIDEO:
          case FT_AUDIO:
          case FT_DOCUMENT:
          case FT_BIGIMAGE:
          case FT_LONGSTR:
						if(*(PULONG)_Datenfeld_Andern.vbWert == ulBytes){
							if(!stDSAndern.ucBackup)
								MemCopy(&_Datenfeld_Andern.vbWert[stDSAndern.vpstFelder[ucSpalte].ulLange],
												&stDSAndern.vpstFelder[ucSpalte].vbWert[*(PBYTE)stDSAndern.vpstFelder[ucSpalte].vbWert + 1], ulBytes);
							else
								MemCopy(&_Datenfeld_Andern.vbWert[stDSAndern.vpstFelder[ucSpalte].ulLange],
												&stDSAndern.vpstFelder[ucSpalte].vbWert[stDSAndern.vpstFelder[ucSpalte].ulLange], ulBytes);
						}
            else{
              vbNeuerWert = VMBlock(vmDBFelder, stDSAndern.vpstFelder[ucSpalte].ulLange + ulBytes);
              MemCopy(vbNeuerWert, _Datenfeld_Andern.vbWert, stDSAndern.vpstFelder[ucSpalte].ulLange);
              MemCopy(vbNeuerWert, &ulBytes, BY_ULONG);
              if(!stDSAndern.ucBackup)
                MemCopy(&vbNeuerWert[stDSAndern.vpstFelder[ucSpalte].ulLange],
                        &stDSAndern.vpstFelder[ucSpalte].vbWert[*(PBYTE)stDSAndern.vpstFelder[ucSpalte].vbWert + 1], ulBytes);
              else MemCopy(&vbNeuerWert[stDSAndern.vpstFelder[ucSpalte].ulLange],
                          &stDSAndern.vpstFelder[ucSpalte].vbWert[stDSAndern.vpstFelder[ucSpalte].ulLange], ulBytes);
              VMFrei(vmDBFelder, _Datenfeld_Andern.vbWert);
              _Datenfeld_Andern.vbWert = vbNeuerWert;
            }
            if(!stDSAndern.ucBackup){
              VMFrei(stDSAndern.vpstFelder[ucSpalte].vbWert);
              stDSAndern.vpstFelder[ucSpalte].vbWert = VMBlock(stDSAndern.vpstFelder[ucSpalte].ulLange + ulBytes);
              MemCopy(stDSAndern.vpstFelder[ucSpalte].vbWert, _Datenfeld_Andern.vbWert, stDSAndern.vpstFelder[ucSpalte].ulLange + ulBytes);
            } break;
          default:
						MemCopy(_Datenfeld_Andern.vbWert, stDSAndern.vpstFelder[ucSpalte].vbWert, stDSAndern.vpstFelder[ucSpalte].ulLange);
        }

        lAnfang = _Datensatz_Andern->vstDBFelder[ucSpalte].lPosition;
        cVersuche = 4;
        do{ 
          ucInfo = DB_KEINFEHLER;
          if(INVALID_HANDLE_VALUE != (hDatei = CreateFile(vstTabellen[stDSAndern.ucTabelle].vbDateiName_dbd, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING,
                                                          FILE_FLAG_OVERLAPPED | FILE_ATTRIBUTE_ARCHIVE | FILE_FLAG_WRITE_THROUGH, NULL))){
						if(vstTabellen[stDSAndern.ucTabelle].ucAttribute & AT_CRYPT){
							if(GetFileSizeEx(hDatei, &liBytes_File)){
								VMBLOCK vbFile_dpd = VMBlock(liBytes_File.LowPart);
								if(!LeseDatei(hDatei, vbFile_dpd, liBytes_File.LowPart, 0, ucInfo)){
									VMBLOCK vbFile_Crypt = nullptr;
									if(!DeCryptDatei(vbFile_dpd, vbFile_Crypt, liBytes_File)){
										if(vbFile_Crypt) VMFrei(vbFile_Crypt); VMFrei(vbFile_dpd); ucInfo = DB_CRYPTFEHLER;
									}
									else{
										MemCopy(&vbFile_Crypt[lAnfang], stDSAndern.vpstFelder[ucSpalte].vbWert, stDSAndern.vpstFelder[ucSpalte].ulLange);

										VMFrei(vbFile_dpd); vbFile_dpd = nullptr;
										if(!EnCryptDatei(vbFile_Crypt, vbFile_dpd, liBytes_File)){
											if(vbFile_dpd) VMFrei(vbFile_dpd); ucInfo = DB_CRYPTFEHLER;
										}
										else SchreibeDatei(hDatei, vbFile_dpd, liBytes_File.LowPart, 0, ucInfo);
										VMFrei(vbFile_Crypt);
									}
								}
								else ucInfo = DB_DATEIFEHLER;
								VMFrei(vbFile_dpd); 
							}
							else ucInfo = DB_DATEIFEHLER;
						}
						else SchreibeDatei(hDatei, stDSAndern.vpstFelder[ucSpalte].vbWert, stDSAndern.vpstFelder[ucSpalte].ulLange, lAnfang, ucInfo);
            CloseHandle(hDatei);
          }
          else ucInfo = DB_DATEIFEHLER;

          if(ucInfo){
            if(hDatei != INVALID_HANDLE_VALUE) CloseHandle(hDatei);
            if(--cVersuche == 0){
              BYTE ucFehlercode = ucInfo;
              for(BYTE ucSpalte_RB = 0; ucSpalte_RB <= ucSpalte; ucSpalte_RB++){
                if(stDSAndern.vpstRollbackFelder[ucSpalte_RB].vbWert){
                  switch(FeldTyp(vstTabellen[stDSAndern.ucTabelle].vucStatusSpalten[ucSpalte_RB])){
                    case FT_VIDEO:
                    case FT_AUDIO:
                    case FT_DOCUMENT:
                    case FT_BIGIMAGE:
                    case FT_LONGSTR:
											ulBytes = vasExternDateipfad->Length() + *(PBYTE)&stDSAndern.vpstRollbackFelder[ucSpalte_RB].vbWert[4] + 22;
                      vbExterneDatei = VMBlock(ulBytes--); vbExterneDatei[ulBytes] = 0;
                      MemCopy(vbExterneDatei, vasExternDateipfad->c_Str(), vasExternDateipfad->Length());

                      if(cVergleich){
                        MemCopy(&vbExterneDatei[vasExternDateipfad->Length()], &_Datensatz_Andern->vstDBFelder[ucSpalte_RB].stFeld.vbWert[5],
                                *(PBYTE)&_Datensatz_Andern->vstDBFelder[ucSpalte_RB].stFeld.vbWert[4] + 21);

                        cVersuche = 4;
                        do{
                          if(!DeleteFile(vbExterneDatei)){
                            ucInfo = DB_DATEIFEHLER;
                            if(--cVersuche == 0){
                              COStringA asEintrag(cDBEngine); asEintrag += "DatenSatzSchreibenAndern /Fehlerstelle: 7 - ";
                              asEintrag += cKeinLoschzugriff; asEintrag += vbExterneDatei;
                              asEintrag += " - Manuelles löschen möglich, wenn keine Fehlerstelle 8 folgt";
                              FehlerEintrag(pBasisServer->asName, asEintrag.c_Str(), ucInfo); ucInfo = 0;
                            }
                            Sleep(1000);
                          }
                          else ucInfo = DB_KEINFEHLER;
                        }
                        while(ucInfo);
                      }

                      VMFreiS(vmDBFelder, _Datensatz_Andern->vstDBFelder[ucSpalte_RB].stFeld.vbWert);
                      _Datensatz_Andern->vstDBFelder[ucSpalte_RB].stFeld.vbWert = VMBlockS(vmDBFelder, stDSAndern.vpstRollbackFelder[ucSpalte_RB].ulLange
                                                                                           + *(PULONG)stDSAndern.vpstRollbackFelder[ucSpalte_RB].vbWert);
                      MemCopy(_Datensatz_Andern->vstDBFelder[ucSpalte_RB].stFeld.vbWert, stDSAndern.vpstRollbackFelder[ucSpalte_RB].vbWert,
                              stDSAndern.vpstRollbackFelder[ucSpalte_RB].ulLange + *(PULONG)stDSAndern.vpstRollbackFelder[ucSpalte_RB].vbWert);

                      MemCopy(&vbExterneDatei[vasExternDateipfad->Length()], &stDSAndern.vpstRollbackFelder[ucSpalte_RB].vbWert[5],
                              *(PBYTE)&stDSAndern.vpstRollbackFelder[ucSpalte_RB].vbWert[4] + 21);
                      ulBytes = *(PULONG)stDSAndern.vpstRollbackFelder[ucSpalte_RB].vbWert;

                      cVersuche = 4;
                      do{
                        ucInfo = DB_KEINFEHLER;
                        if(INVALID_HANDLE_VALUE != (hDatei = CreateFile(vbExterneDatei, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
                                                                        FILE_FLAG_OVERLAPPED | FILE_ATTRIBUTE_ARCHIVE | FILE_FLAG_WRITE_THROUGH, NULL))){
                          SchreibeDatei(hDatei, &stDSAndern.vpstRollbackFelder[ucSpalte_RB].vbWert[stDSAndern.vpstRollbackFelder[ucSpalte_RB].ulLange],
                                        ulBytes, 0, ucInfo);
                          CloseHandle(hDatei);
                        }
                        else ucInfo = DB_DATEIFEHLER;

                        if(ucInfo){
                          if(hDatei != INVALID_HANDLE_VALUE) CloseHandle(hDatei);
                          if(--cVersuche == 0){
                            COStringA asEintrag(cDBEngine); asEintrag += "DatenSatzSchreibenAndern /Fehlerstelle: 8 - ";
                            asEintrag += cKeinSchreibzugriff; asEintrag += vbExterneDatei; FehlerEintrag(pBasisServer->asName, asEintrag.c_Str(), ucInfo);
                            ucInfo = 0;
                          }
                        }
                        Sleep(1000);
                      }
                      while(ucInfo);
                      VMFrei(vbExterneDatei); break;
                    case FT_SMALLIMAGE:
											ulBytes = vasExternDateipfad->Length() + *(PBYTE)&stDSAndern.vpstRollbackFelder[ucSpalte_RB].vbWert[2] + 22;
                      vbExterneDatei = VMBlock(ulBytes--); vbExterneDatei[ulBytes] = 0;
                      MemCopy(vbExterneDatei, vasExternDateipfad->c_Str(), vasExternDateipfad->Length());

                      if(cVergleich){
                        MemCopy(&vbExterneDatei[vasExternDateipfad->Length()], &_Datensatz_Andern->vstDBFelder[ucSpalte_RB].stFeld.vbWert[3],
                                *(PBYTE)&_Datensatz_Andern->vstDBFelder[ucSpalte_RB].stFeld.vbWert[2] + 21);

                        cVersuche = 4;
                        do{
                          if(!DeleteFile(vbExterneDatei)){
                            ucInfo = DB_DATEIFEHLER;
                            if(--cVersuche == 0){
                              COStringA asEintrag(cDBEngine); asEintrag += "DatenSatzSchreibenAndern /Fehlerstelle: 9 - ";
                              asEintrag += cKeinLoschzugriff; asEintrag += vbExterneDatei;
                              asEintrag += " - Manuelles löschen möglich, wenn keine Fehlerstelle 10 folgt";
                              FehlerEintrag(pBasisServer->asName, asEintrag.c_Str(), ucInfo); ucInfo = 0;
                            }
                            Sleep(1000);
                          }
                          else ucInfo = DB_KEINFEHLER;
                        }
                        while(ucInfo);
                      }

                      VMFreiS(vmDBFelder, _Datensatz_Andern->vstDBFelder[ucSpalte_RB].stFeld.vbWert);
                      _Datensatz_Andern->vstDBFelder[ucSpalte_RB].stFeld.vbWert =
                        VMBlockS(vmDBFelder, stDSAndern.vpstRollbackFelder[ucSpalte_RB].ulLange + *(PUSHORT)stDSAndern.vpstRollbackFelder[ucSpalte_RB].vbWert);
                      MemCopy(_Datensatz_Andern->vstDBFelder[ucSpalte_RB].stFeld.vbWert, stDSAndern.vpstRollbackFelder[ucSpalte_RB].vbWert,
                              stDSAndern.vpstRollbackFelder[ucSpalte_RB].ulLange + *(PUSHORT)stDSAndern.vpstRollbackFelder[ucSpalte_RB].vbWert);

                      MemCopy(&vbExterneDatei[vasExternDateipfad->Length()], &stDSAndern.vpstRollbackFelder[ucSpalte_RB].vbWert[3],
                              *(PBYTE)&stDSAndern.vpstRollbackFelder[ucSpalte_RB].vbWert[2] + 21);
                      ulBytes = *(PUSHORT)stDSAndern.vpstRollbackFelder[ucSpalte_RB].vbWert;

                      cVersuche = 4;
                      do{
                        ucInfo = DB_KEINFEHLER;
                        if(INVALID_HANDLE_VALUE !=
                          (hDatei = CreateFile(vbExterneDatei, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
                                               FILE_FLAG_OVERLAPPED | FILE_ATTRIBUTE_ARCHIVE | FILE_FLAG_WRITE_THROUGH, NULL))){
                          SchreibeDatei(hDatei, &stDSAndern.vpstRollbackFelder[ucSpalte_RB].vbWert[stDSAndern.vpstRollbackFelder[ucSpalte_RB].ulLange],
                                        ulBytes, 0, ucInfo);
                          CloseHandle(hDatei);
                        }
                        else ucInfo = DB_DATEIFEHLER;

                        if(ucInfo){
                          if(hDatei != INVALID_HANDLE_VALUE) CloseHandle(hDatei);
                          if(--cVersuche == 0){
                            COStringA asEintrag(cDBEngine); asEintrag += "DatenSatzSchreibenAndern /Fehlerstelle: 10 - ";
                            asEintrag += cKeinSchreibzugriff; asEintrag += vbExterneDatei; FehlerEintrag(pBasisServer->asName, asEintrag.c_Str(), ucInfo);
                            ucInfo = 0;
                          }
                          Sleep(1000);
                        }
                      }
                      while(ucInfo);
                      VMFrei(vbExterneDatei); break;
                    default:
											MemCopy(_Datensatz_Andern->vstDBFelder[ucSpalte_RB].stFeld.vbWert, stDSAndern.vpstRollbackFelder[ucSpalte_RB].vbWert,
                                     stDSAndern.vpstRollbackFelder[ucSpalte_RB].ulLange);
                  }
                  _Datensatz_Andern->vstDBFelder[ucSpalte].ucTTL = 10;
                }
              }
              COStringA asEintrag(cDBEngine); asEintrag += "DatenSatzSchreibenAndern /Fehlerstelle: 11 - ";
              asEintrag += cKeinSchreibzugriff; asEintrag += vstTabellen[stDSAndern.ucTabelle].vbDateiName_dbd;
              FehlerEintrag(pBasisServer->asName, asEintrag.c_Str(), ucInfo); ucInfo = ucFehlercode; return ucInfo;
            }
						Sleep(1000);
          }
        }
        while(ucInfo);
        lAnfangNachster = 0;
      }
      else if(_Datenfeld_Andern.ulLange == stDSAndern.vpstFelder[ucSpalte].ulLange && vbDatenDatei){
        switch(ucFeldtyp){
          case FT_SMALLIMAGE:
						if(*(PUSHORT)_Datenfeld_Andern.vbWert == (USHORT)ulBytes){
							if(!stDSAndern.ucBackup)
								MemCopy(&_Datenfeld_Andern.vbWert[stDSAndern.vpstFelder[ucSpalte].ulLange],
												&stDSAndern.vpstFelder[ucSpalte].vbWert[*(PBYTE)stDSAndern.vpstFelder[ucSpalte].vbWert + 1], ulBytes);
							else
								MemCopy(&_Datenfeld_Andern.vbWert[stDSAndern.vpstFelder[ucSpalte].ulLange],
												&stDSAndern.vpstFelder[ucSpalte].vbWert[stDSAndern.vpstFelder[ucSpalte].ulLange], ulBytes);
						}
            else{
              vbNeuerWert = VMBlock(vmDBFelder, stDSAndern.vpstFelder[ucSpalte].ulLange + ulBytes);
              MemCopy(vbNeuerWert, _Datenfeld_Andern.vbWert, stDSAndern.vpstFelder[ucSpalte].ulLange);
              MemCopy(vbNeuerWert, &ulBytes, BY_USHORT);
              if(!stDSAndern.ucBackup)
                MemCopy(&vbNeuerWert[stDSAndern.vpstFelder[ucSpalte].ulLange],
                        &stDSAndern.vpstFelder[ucSpalte].vbWert[*(PBYTE)stDSAndern.vpstFelder[ucSpalte].vbWert + 1], ulBytes);
              else
                MemCopy(&vbNeuerWert[stDSAndern.vpstFelder[ucSpalte].ulLange],
                        &stDSAndern.vpstFelder[ucSpalte].vbWert[stDSAndern.vpstFelder[ucSpalte].ulLange], ulBytes);
              VMFrei(vmDBFelder, _Datenfeld_Andern.vbWert);
              _Datenfeld_Andern.vbWert = vbNeuerWert;
            }
            if(!stDSAndern.ucBackup){
              VMFrei(stDSAndern.vpstFelder[ucSpalte].vbWert);
              stDSAndern.vpstFelder[ucSpalte].vbWert = VMBlock(stDSAndern.vpstFelder[ucSpalte].ulLange + ulBytes);
              MemCopy(stDSAndern.vpstFelder[ucSpalte].vbWert, _Datenfeld_Andern.vbWert, stDSAndern.vpstFelder[ucSpalte].ulLange + ulBytes);
            } break;
          case FT_VIDEO:
          case FT_AUDIO:
          case FT_DOCUMENT:
          case FT_BIGIMAGE:
          case FT_LONGSTR:
						if(*(PULONG)_Datenfeld_Andern.vbWert == ulBytes){
							if(!stDSAndern.ucBackup)
								MemCopy(&_Datenfeld_Andern.vbWert[stDSAndern.vpstFelder[ucSpalte].ulLange],
												&stDSAndern.vpstFelder[ucSpalte].vbWert[*(PBYTE)stDSAndern.vpstFelder[ucSpalte].vbWert + 1], ulBytes);
							else
								MemCopy(&_Datenfeld_Andern.vbWert[stDSAndern.vpstFelder[ucSpalte].ulLange],
												&stDSAndern.vpstFelder[ucSpalte].vbWert[stDSAndern.vpstFelder[ucSpalte].ulLange], ulBytes);
						}
            else{
              vbNeuerWert = VMBlock(vmDBFelder, stDSAndern.vpstFelder[ucSpalte].ulLange + ulBytes);
              MemCopy(vbNeuerWert, _Datenfeld_Andern.vbWert, stDSAndern.vpstFelder[ucSpalte].ulLange);
              MemCopy(vbNeuerWert, &ulBytes, BY_ULONG);
              if(!stDSAndern.ucBackup)
                MemCopy(&vbNeuerWert[stDSAndern.vpstFelder[ucSpalte].ulLange],
                        &stDSAndern.vpstFelder[ucSpalte].vbWert[*(PBYTE)stDSAndern.vpstFelder[ucSpalte].vbWert + 1], ulBytes);
              else
                MemCopy(&vbNeuerWert[stDSAndern.vpstFelder[ucSpalte].ulLange],
                        &stDSAndern.vpstFelder[ucSpalte].vbWert[stDSAndern.vpstFelder[ucSpalte].ulLange], ulBytes);
              VMFrei(vmDBFelder, _Datenfeld_Andern.vbWert);
              _Datenfeld_Andern.vbWert = vbNeuerWert;
            }
            if(!stDSAndern.ucBackup){
              VMFrei(stDSAndern.vpstFelder[ucSpalte].vbWert);
              stDSAndern.vpstFelder[ucSpalte].vbWert = VMBlock(stDSAndern.vpstFelder[ucSpalte].ulLange + ulBytes);
              MemCopy(stDSAndern.vpstFelder[ucSpalte].vbWert, _Datenfeld_Andern.vbWert, stDSAndern.vpstFelder[ucSpalte].ulLange + ulBytes);
            } break;
          default:
						MemCopy(_Datenfeld_Andern.vbWert, stDSAndern.vpstFelder[ucSpalte].vbWert, stDSAndern.vpstFelder[ucSpalte].ulLange);
        }
        lAnfangNachster -= _Datenfeld_Andern.ulLange;
        MemCopy(&vbDatenDatei[lAnfangNachster], stDSAndern.vpstFelder[ucSpalte].vbWert, stDSAndern.vpstFelder[ucSpalte].ulLange);
        lAnfangNachster += stDSAndern.vpstFelder[ucSpalte].ulLange;
      }
      else{
        switch(ucFeldtyp){
          case FT_SMALLIMAGE:
						if(stDSAndern.vpstFelder[ucSpalte].ulLange){
							vbNeuerWert = VMBlock(vmDBFelder, stDSAndern.vpstFelder[ucSpalte].ulLange + ulBytes);
							MemCopy(vbNeuerWert, &ulBytes, BY_USHORT);
							if(!stDSAndern.ucBackup){
								MemCopy(&vbNeuerWert[2], stDSAndern.vpstFelder[ucSpalte].vbWert, BY_BYTE);
								if(vbExterneDatei){ MemCopy(&vbNeuerWert[3], vbExterneDatei, 21); VMFrei(vbExterneDatei); vbExterneDatei = nullptr; }
								else MemCopy(&vbNeuerWert[3], &_Datenfeld_Andern.vbWert[3], 21);
								MemCopy(&vbNeuerWert[24], &stDSAndern.vpstFelder[ucSpalte].vbWert[1], *(PBYTE)stDSAndern.vpstFelder[ucSpalte].vbWert);
								MemCopy(&vbNeuerWert[stDSAndern.vpstFelder[ucSpalte].ulLange],
												&stDSAndern.vpstFelder[ucSpalte].vbWert[*(PBYTE)stDSAndern.vpstFelder[ucSpalte].vbWert + 1], ulBytes);
							}
							else{
								MemCopy(&vbNeuerWert[2], &stDSAndern.vpstFelder[ucSpalte].vbWert[2], BY_BYTE);
								if(vbExterneDatei){ MemCopy(&vbNeuerWert[3], vbExterneDatei, 21); VMFrei(vbExterneDatei); vbExterneDatei = nullptr; }
								else MemCopy(&vbNeuerWert[3], &_Datenfeld_Andern.vbWert[3], 21);
								MemCopy(&vbNeuerWert[24], &stDSAndern.vpstFelder[ucSpalte].vbWert[24], *(PBYTE)&stDSAndern.vpstFelder[ucSpalte].vbWert[2]);
								MemCopy(&vbNeuerWert[stDSAndern.vpstFelder[ucSpalte].ulLange],
												&stDSAndern.vpstFelder[ucSpalte].vbWert[stDSAndern.vpstFelder[ucSpalte].ulLange], ulBytes);
							}
						}
            VMFrei(vmDBFelder, _Datenfeld_Andern.vbWert);
            if(!stDSAndern.vpstFelder[ucSpalte].ulLange) _Datenfeld_Andern.vbWert = nullptr;
            else{
              _Datenfeld_Andern.vbWert = vbNeuerWert;
              if(!stDSAndern.ucBackup){
                VMFrei(stDSAndern.vpstFelder[ucSpalte].vbWert);
                stDSAndern.vpstFelder[ucSpalte].vbWert = VMBlock(stDSAndern.vpstFelder[ucSpalte].ulLange + ulBytes);
                MemCopy(stDSAndern.vpstFelder[ucSpalte].vbWert, _Datenfeld_Andern.vbWert, stDSAndern.vpstFelder[ucSpalte].ulLange + ulBytes);
              }
            }	break;
          case FT_VIDEO:
          case FT_AUDIO:
          case FT_DOCUMENT:
          case FT_BIGIMAGE:
          case FT_LONGSTR: 
						if(stDSAndern.vpstFelder[ucSpalte].ulLange){
							vbNeuerWert = VMBlock(vmDBFelder, stDSAndern.vpstFelder[ucSpalte].ulLange + ulBytes);
							MemCopy(vbNeuerWert, &ulBytes, BY_ULONG);
							if(!stDSAndern.ucBackup){
								MemCopy(&vbNeuerWert[4], stDSAndern.vpstFelder[ucSpalte].vbWert, BY_BYTE);
								if(vbExterneDatei){ MemCopy(&vbNeuerWert[5], vbExterneDatei, 21); VMFrei(vbExterneDatei); vbExterneDatei = nullptr; }
								else MemCopy(&vbNeuerWert[5], &_Datenfeld_Andern.vbWert[5], 21);
								MemCopy(&vbNeuerWert[26], &stDSAndern.vpstFelder[ucSpalte].vbWert[1], *(PBYTE)stDSAndern.vpstFelder[ucSpalte].vbWert);
								MemCopy(&vbNeuerWert[stDSAndern.vpstFelder[ucSpalte].ulLange],
												&stDSAndern.vpstFelder[ucSpalte].vbWert[*(PBYTE)stDSAndern.vpstFelder[ucSpalte].vbWert + 1], ulBytes);
							}
							else{
								MemCopy(&vbNeuerWert[4], &stDSAndern.vpstFelder[ucSpalte].vbWert[4], BY_BYTE);
								if(vbExterneDatei){ MemCopy(&vbNeuerWert[5], vbExterneDatei, 21); VMFrei(vbExterneDatei); vbExterneDatei = nullptr; }
								else MemCopy(&vbNeuerWert[5], &_Datenfeld_Andern.vbWert[5], 21);
								MemCopy(&vbNeuerWert[26], &stDSAndern.vpstFelder[ucSpalte].vbWert[26], *(PBYTE)&stDSAndern.vpstFelder[ucSpalte].vbWert[2]);
								MemCopy(&vbNeuerWert[stDSAndern.vpstFelder[ucSpalte].ulLange],
												&stDSAndern.vpstFelder[ucSpalte].vbWert[stDSAndern.vpstFelder[ucSpalte].ulLange], ulBytes);
							}
						}
            VMFrei(vmDBFelder, _Datenfeld_Andern.vbWert);
            if(!stDSAndern.vpstFelder[ucSpalte].ulLange) _Datenfeld_Andern.vbWert = nullptr;
            else{
              _Datenfeld_Andern.vbWert = vbNeuerWert;
              if(!stDSAndern.ucBackup){
                VMFrei(stDSAndern.vpstFelder[ucSpalte].vbWert);
                stDSAndern.vpstFelder[ucSpalte].vbWert = VMBlock(stDSAndern.vpstFelder[ucSpalte].ulLange + ulBytes);
                MemCopy(stDSAndern.vpstFelder[ucSpalte].vbWert, _Datenfeld_Andern.vbWert, stDSAndern.vpstFelder[ucSpalte].ulLange + ulBytes);
              }
            }	break;
          default:
						VMFrei(vmDBFelder, _Datenfeld_Andern.vbWert);
            _Datenfeld_Andern.vbWert = VMBlock(vmDBFelder, stDSAndern.vpstFelder[ucSpalte].ulLange);
            MemCopy(_Datenfeld_Andern.vbWert, stDSAndern.vpstFelder[ucSpalte].vbWert, stDSAndern.vpstFelder[ucSpalte].ulLange);
        }

        long lDifferenz = stDSAndern.vpstFelder[ucSpalte].ulLange - _Datenfeld_Andern.ulLange;
        lSumDifferenz += lDifferenz;

        if(!vbDatenDatei){
          lAnfang = _Datensatz_Andern->vstDBFelder[ucSpalte].lPosition;
          lIndexPosition = (vstTabellen[stDSAndern.ucTabelle].ucSpalten - ucSpalte - 1) * 4;
          lIndexPosition += ((vstTabellen[stDSAndern.ucTabelle].vlTabelle->Number() - _Datensatz_Andern->ulNummer) * vstTabellen[stDSAndern.ucTabelle].ucSpalten * 4) + 4;
          vbIndexDatei = VMBlock(lIndexPosition);
          lIndexPointer = 0;
        }
        else lIndexPointer = lIndexPointerNeu;

        if(ucSpalte != vstTabellen[stDSAndern.ucTabelle].ucSpalten - 1){
          for(BYTE ucSpalte_1 = ucSpalte + 1; ucSpalte_1 < vstTabellen[stDSAndern.ucTabelle].ucSpalten; ucSpalte_1++){
            _Datensatz_Andern->vstDBFelder[ucSpalte_1].lPosition += lDifferenz;
            MemCopy(&vbIndexDatei[lIndexPointer], &_Datensatz_Andern->vstDBFelder[ucSpalte_1].lPosition, BY_LONG);
            lIndexPointer += BY_LONG;
          }
        }

        if(!vbDatenDatei){
          cVersuche = 4;
          do{
            ucInfo = DB_KEINFEHLER;
            if(INVALID_HANDLE_VALUE != (hDatei = CreateFile(vstTabellen[stDSAndern.ucTabelle].vbDateiName_dbd, GENERIC_READ, 0, NULL, OPEN_EXISTING,
                                                            FILE_FLAG_OVERLAPPED | FILE_ATTRIBUTE_ARCHIVE, NULL))){
              lAnfangNachster = _Datensatz_Andern->vstDBFelder[ucSpalte].lPosition + _Datenfeld_Andern.ulLange;
              ulBytes_Datendatei = vplLetztePositionTab[stDSAndern.ucTabelle] - lAnfangNachster + stDSAndern.vpstFelder[ucSpalte].ulLange;
              vbDatenDatei = VMBlock(ulBytes_Datendatei);

              if(vstTabellen[stDSAndern.ucTabelle].ucAttribute & AT_CRYPT){
                if(GetFileSizeEx(hDatei, &liBytes_File)){
                  VMBLOCK vbFile_dpd = VMBlock(liBytes_File.LowPart);
                  if(!LeseDatei(hDatei, vbFile_dpd, liBytes_File.LowPart, 0, ucInfo)){
                    VMBLOCK vbFile_Crypt = nullptr;
                    if(!DeCryptDatei(vbFile_dpd, vbFile_Crypt, liBytes_File)){
                      if(vbFile_Crypt) VMFrei(vbFile_Crypt); VMFrei(vbFile_dpd); ucInfo = DB_CRYPTFEHLER;
                    }
                    else{
                      MemCopy(&vbDatenDatei[stDSAndern.vpstFelder[ucSpalte].ulLange], &vbFile_Crypt[lAnfangNachster],
                              ulBytes_Datendatei - stDSAndern.vpstFelder[ucSpalte].ulLange);
                      VMFrei(vbFile_Crypt);
                    }
                  }
                  VMFrei(vbFile_dpd);
                }
                else ucInfo = DB_DATEIFEHLER;
              }
              else LeseDatei(hDatei, &vbDatenDatei[stDSAndern.vpstFelder[ucSpalte].ulLange],
                             ulBytes_Datendatei - stDSAndern.vpstFelder[ucSpalte].ulLange, lAnfangNachster, ucInfo);
              CloseHandle(hDatei); ucInfo = DB_KEINFEHLER;
            }
            else ucInfo = DB_DATEIFEHLER;

            if(ucInfo){
              if(INVALID_HANDLE_VALUE != hDatei) CloseHandle(hDatei);
              if(vbDatenDatei){ VMFrei(vbDatenDatei); vbDatenDatei = nullptr; }
              if(--cVersuche == 0){
                VMFrei(vbIndexDatei); BYTE ucFehlercode = ucInfo;
                VMFreiS(vmDBFelder, _Datenfeld_Andern.vbWert);
                switch(FeldTyp(vstTabellen[stDSAndern.ucTabelle].vucStatusSpalten[ucSpalte])){
                  case FT_VIDEO:
                  case FT_AUDIO:
                  case FT_DOCUMENT:
                  case FT_BIGIMAGE:
                  case FT_LONGSTR:
										ulBytes = vasExternDateipfad->Length() + *(PBYTE)&stDSAndern.vpstRollbackFelder[ucSpalte].vbWert[4] + 22;
                    vbExterneDatei = VMBlock(ulBytes--); vbExterneDatei[ulBytes] = NULL;
                    MemCopy(vbExterneDatei, vasExternDateipfad->c_Str(), vasExternDateipfad->Length());

                    if(cVergleich){
                      MemCopy(&vbExterneDatei[vasExternDateipfad->Length()], &_Datenfeld_Andern.vbWert[5], *(PBYTE)&_Datenfeld_Andern.vbWert[4] + 21);

                      cVersuche = 4;
                      do{
                        if(!DeleteFile(vbExterneDatei)){
                          ucInfo = DB_DATEIFEHLER;
                          if(--cVersuche == 0){
                            COStringA asEintrag(cDBEngine); asEintrag += "DatenSatzSchreibenAndern /Fehlerstelle: 12 - ";
                            asEintrag += cKeinLoschzugriff; asEintrag += vbExterneDatei;
                            asEintrag += " - Manuelles löschen möglich, wenn keine Fehlerstelle 13 folgt";
                            FehlerEintrag(pBasisServer->asName, asEintrag.c_Str(), ucInfo); ucInfo = 0;
                          }
                          Sleep(1000);
                        }
                        else ucInfo = DB_KEINFEHLER;
                      }
                      while(ucInfo);
                    }

                    _Datenfeld_Andern.vbWert = VMBlockS(vmDBFelder, stDSAndern.vpstRollbackFelder[ucSpalte].ulLange
                                                        + *(PULONG)stDSAndern.vpstRollbackFelder[ucSpalte].vbWert);
                    MemCopy(_Datenfeld_Andern.vbWert, stDSAndern.vpstRollbackFelder[ucSpalte].vbWert,
                            stDSAndern.vpstRollbackFelder[ucSpalte].ulLange + *(PULONG)stDSAndern.vpstRollbackFelder[ucSpalte].vbWert);

                    MemCopy(&vbExterneDatei[vasExternDateipfad->Length()], &stDSAndern.vpstRollbackFelder[ucSpalte].vbWert[5],
                            *(PBYTE)&stDSAndern.vpstRollbackFelder[ucSpalte].vbWert[4] + 21);
                    ulBytes = *(PULONG)stDSAndern.vpstRollbackFelder[ucSpalte].vbWert;

                    cVersuche = 4;
                    do{
                      ucInfo = DB_KEINFEHLER;
                      if(INVALID_HANDLE_VALUE != (hDatei = CreateFile(vbExterneDatei, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
                                                                      FILE_FLAG_OVERLAPPED | FILE_ATTRIBUTE_ARCHIVE | FILE_FLAG_WRITE_THROUGH, NULL))){
                        SchreibeDatei(hDatei, &stDSAndern.vpstRollbackFelder[ucSpalte].vbWert[stDSAndern.vpstRollbackFelder[ucSpalte].ulLange], ulBytes, 0, ucInfo);
                        CloseHandle(hDatei);
                      }
                      else ucInfo = DB_DATEIFEHLER;

                      if(ucInfo){
                        if(hDatei != INVALID_HANDLE_VALUE) CloseHandle(hDatei);
                        if(--cVersuche == 0){
                          COStringA asEintrag(cDBEngine); asEintrag += "DatenSatzSchreibenAndern /Fehlerstelle: 13 - ";
                          asEintrag += cKeinSchreibzugriff; asEintrag += vbExterneDatei; FehlerEintrag(pBasisServer->asName, asEintrag.c_Str(), ucInfo);
                          ucInfo = 0;
                        }
                        Sleep(1000);
                      }
                    }
                    while(ucInfo);
                    VMFrei(vbExterneDatei); break;
                  case FT_SMALLIMAGE:
										if(cVergleich){
											ulBytes = vasExternDateipfad->Length() + *(PBYTE)&_Datenfeld_Andern.vbWert[2] + 22;
											vbExterneDatei = VMBlock(ulBytes--); vbExterneDatei[ulBytes] = 0;
											MemCopy(vbExterneDatei, vasExternDateipfad->c_Str(), vasExternDateipfad->Length());
											MemCopy(&vbExterneDatei[vasExternDateipfad->Length()], &_Datenfeld_Andern.vbWert[3], *(PBYTE)&_Datenfeld_Andern.vbWert[2] + 21);

											cVersuche = 4;
											do{
												if(!DeleteFile(vbExterneDatei)){
													ucInfo = DB_DATEIFEHLER;
													if(--cVersuche == 0){
														COStringA asEintrag(cDBEngine); asEintrag += "DatenSatzSchreibenAndern /Fehlerstelle: 14 - ";
														asEintrag += cKeinLoschzugriff; asEintrag += vbExterneDatei; asEintrag += " - Manuelles löschen möglich, wenn keine Fehlerstelle 15 folgt";
														FehlerEintrag(pBasisServer->asName, asEintrag.c_Str(), ucInfo); ucInfo = 0;
													}
													Sleep(1000);
												}
												else ucInfo = DB_KEINFEHLER;
											}
											while(ucInfo);
											VMFrei(vbExterneDatei);
										}

                    _Datenfeld_Andern.vbWert = VMBlockS(vmDBFelder, stDSAndern.vpstRollbackFelder[ucSpalte].ulLange
                                                        + *(PUSHORT)stDSAndern.vpstRollbackFelder[ucSpalte].vbWert);
                    MemCopy(_Datenfeld_Andern.vbWert, stDSAndern.vpstRollbackFelder[ucSpalte].vbWert,
                            stDSAndern.vpstRollbackFelder[ucSpalte].ulLange + *(PUSHORT)stDSAndern.vpstRollbackFelder[ucSpalte].vbWert);

                    ulBytes = vasExternDateipfad->Length() + *(PBYTE)&stDSAndern.vpstRollbackFelder[ucSpalte].vbWert[2] + 22;
                    vbExterneDatei = VMBlock(ulBytes--); vbExterneDatei[ulBytes] = 0;
                    MemCopy(vbExterneDatei, vasExternDateipfad->c_Str(), vasExternDateipfad->Length());
                    MemCopy(&vbExterneDatei[vasExternDateipfad->Length()], &stDSAndern.vpstRollbackFelder[ucSpalte].vbWert[3],
                            *(PBYTE)&stDSAndern.vpstRollbackFelder[ucSpalte].vbWert[2] + 21);
                    ulBytes = *(PUSHORT)stDSAndern.vpstRollbackFelder[ucSpalte].vbWert;

                    cVersuche = 4;
                    do{
                      ucInfo = DB_KEINFEHLER;
                      if(INVALID_HANDLE_VALUE != (hDatei = CreateFile(vbExterneDatei, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
                                                                      FILE_FLAG_OVERLAPPED | FILE_ATTRIBUTE_ARCHIVE | FILE_FLAG_WRITE_THROUGH, NULL))){
                        SchreibeDatei(hDatei, &stDSAndern.vpstRollbackFelder[ucSpalte].vbWert[stDSAndern.vpstRollbackFelder[ucSpalte].ulLange], ulBytes, 0, ucInfo);
                        CloseHandle(hDatei);
                      }

                      if(ucInfo){
                        if(INVALID_HANDLE_VALUE != hDatei) CloseHandle(hDatei);
                        if(--cVersuche == 0){
                          COStringA asEintrag(cDBEngine); asEintrag += "DatenSatzSchreibenAndern /Fehlerstelle: 15 - ";
                          asEintrag += cKeinSchreibzugriff; asEintrag += vbExterneDatei; FehlerEintrag(pBasisServer->asName, asEintrag.c_Str(), ucInfo);
                          ucInfo = 0;
                        }
                        Sleep(1000);
                      }
                    }
                    while(ucInfo);
                    VMFrei(vbExterneDatei); break;
                  default:
										_Datenfeld_Andern.vbWert = VMBlock(vmDBFelder, stDSAndern.vpstRollbackFelder[ucSpalte].ulLange);
                    MemCopy(_Datenfeld_Andern.vbWert, stDSAndern.vpstRollbackFelder[ucSpalte].vbWert, stDSAndern.vpstRollbackFelder[ucSpalte].ulLange);
                }

                if(ucSpalte != vstTabellen[stDSAndern.ucTabelle].ucSpalten - 1){
                  for(BYTE ucSpalte_1 = ucSpalte + 1; ucSpalte_1 < vstTabellen[stDSAndern.ucTabelle].ucSpalten; ucSpalte_1++)
                    _Datensatz_Andern->vstDBFelder[ucSpalte_1].lPosition -= lDifferenz;
                }
                COStringA asEintrag(cDBEngine); asEintrag += "DatenSatzSchreibenAndern /Fehlerstelle: 16 - ";
                asEintrag += cKeinLesezugriff; asEintrag += vstTabellen[stDSAndern.ucTabelle].vbDateiName_dbd;
                FehlerEintrag(pBasisServer->asName, asEintrag.c_Str(), ucInfo); ucInfo = ucFehlercode; return ucInfo;
              }
            }
            Sleep(1000);
          }
          while(ucInfo);

          MemCopy(vbDatenDatei, stDSAndern.vpstFelder[ucSpalte].vbWert, stDSAndern.vpstFelder[ucSpalte].ulLange);
          lAnfangNachster = stDSAndern.vpstFelder[ucSpalte].ulLange;
        }
        else{
          ulBytes = ulBytes_Datendatei; ulBytes += lDifferenz;
          VMBLOCK vbDatenDatei_neu = VMBlock(ulBytes);
          lAnfangNachster -= _Datenfeld_Andern.ulLange;
          MemCopy(vbDatenDatei_neu, vbDatenDatei, lAnfangNachster);
          MemCopy(&vbDatenDatei_neu[lAnfangNachster], stDSAndern.vpstFelder[ucSpalte].vbWert, stDSAndern.vpstFelder[ucSpalte].ulLange);
          lAnfangNachster += stDSAndern.vpstFelder[ucSpalte].ulLange;
          MemCopy(&vbDatenDatei_neu[lAnfangNachster], &vbDatenDatei[lAnfangNachster - lDifferenz], ulBytes_Datendatei - lAnfangNachster + lDifferenz);
          ulBytes_Datendatei = ulBytes;
          VMFrei(vbDatenDatei); vbDatenDatei = vbDatenDatei_neu;
        }
        _Datenfeld_Andern.ulLange = stDSAndern.vpstFelder[ucSpalte].ulLange;
      }
    }
  }

  if(vbDatenDatei){
    cVersuche = 4;
    PositionAndern(stDSAndern.ucTabelle, _Datensatz_Andern->ulNummer, lSumDifferenz, lIndexPointer, vbIndexDatei);

    do{
      ucInfo = DB_KEINFEHLER;
      if(INVALID_HANDLE_VALUE != (hDatei = CreateFile(vstTabellen[stDSAndern.ucTabelle].vbDateiName_dbi, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING,
                                                      FILE_FLAG_OVERLAPPED | FILE_ATTRIBUTE_ARCHIVE | FILE_FLAG_WRITE_THROUGH, NULL))){
        if(GetFileSizeEx(hDatei, &liBytes_File)){
          if(vstTabellen[stDSAndern.ucTabelle].ucAttribute & AT_CRYPT){
            VMBLOCK vbDatei_dbi = VMBlock(liBytes_File.LowPart);
            if(!LeseDatei(hDatei, vbDatei_dbi, liBytes_File.LowPart, 0, ucInfo)){

              VMBLOCK vbDatei_Crypt = nullptr;
              if(!DeCryptDatei(vbDatei_dbi, vbDatei_Crypt, liBytes_File)){
                VMFrei(vbDatei_dbi); if(vbDatei_Crypt) VMFrei(vbDatei_Crypt); ucInfo = DB_CRYPTFEHLER;
              }
              else{
                MemCopy(&vbDatei_Crypt[liBytes_File.LowPart - lIndexPosition], vbIndexDatei, lIndexPosition);

                VMFrei(vbDatei_dbi); vbDatei_dbi = nullptr;
                if(!EnCryptDatei(vbDatei_Crypt, vbDatei_dbi, liBytes_File)){
                  if(vbDatei_dbi) VMFrei(vbDatei_dbi); ucInfo = DB_CRYPTFEHLER;
                }
                else SchreibeDatei(hDatei, vbDatei_dbi, liBytes_File.LowPart, 0, ucInfo);
                VMFrei(vbDatei_Crypt);
              }
            }
            else ucInfo = DB_DATEIFEHLER;
            VMFrei(vbDatei_dbi);
          }
          else SchreibeDatei(hDatei, vbIndexDatei, lIndexPosition, liBytes_File.LowPart - lIndexPosition, ucInfo);
        }
        else ucInfo = DB_DATEIFEHLER;
        CloseHandle(hDatei);
      }
      else ucInfo = DB_DATEIFEHLER;
      VMFrei(vbIndexDatei);

      if(ucInfo){
        if(hDatei != INVALID_HANDLE_VALUE) CloseHandle(hDatei);
        if(--cVersuche == 0){
          VMFrei(vbIndexDatei); vbIndexDatei = nullptr; VMFrei(vbDatenDatei);
          BYTE ucFehlercode = ucInfo;
          DatenSatzRollback(stDSAndern, lIndexPointer, vbIndexDatei, ucInfo);
          COStringA asEintrag(cDBEngine); asEintrag += "DatenSatzSchreibenAndern /Fehlerstelle: 17 - "; asEintrag += cKeinSchreibzugriff;
          asEintrag += vstTabellen[stDSAndern.ucTabelle].vbDateiName_dbi; FehlerEintrag(pBasisServer->asName, asEintrag.c_Str(), ucInfo);
          ucInfo = ucFehlercode; return ucInfo;
        }
        Sleep(1000);
      }
    }
    while(ucInfo);

    cVersuche = 4; VMBLOCK vbDateiBuffer;
    do{
      ucInfo = DB_KEINFEHLER; vbDateiBuffer = nullptr;
      if(INVALID_HANDLE_VALUE != (hDatei = CreateFile(vstTabellen[stDSAndern.ucTabelle].vbDateiName_dbd, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING,
                                                      FILE_FLAG_OVERLAPPED | FILE_ATTRIBUTE_ARCHIVE | FILE_FLAG_WRITE_THROUGH, NULL))){
        if(lSumDifferenz >= 0){
          if(GetFileSizeEx(hDatei, &liBytes_File)){
            if(vstTabellen[stDSAndern.ucTabelle].ucAttribute & AT_CRYPT){
              VMBLOCK vbDatei_dbd = VMBlock(liBytes_File.LowPart);
              if(!LeseDatei(hDatei, vbDatei_dbd, liBytes_File.LowPart, 0, ucInfo)){

                VMBLOCK vbDatei_Crypt = nullptr;
                if(!DeCryptDatei(vbDatei_dbd, vbDatei_Crypt, liBytes_File)){
                  VMFrei(vbDatei_dbd); if(vbDatei_Crypt) VMFrei(vbDatei_Crypt); ucInfo = DB_CRYPTFEHLER;
                }
                else{
									VMFrei(vbDatei_dbd);
                  vbDatei_dbd = VMBlock(liBytes_File.LowPart + lSumDifferenz);
                  MemCopy(vbDatei_dbd, vbDatei_Crypt, liBytes_File.LowPart);
                  MemCopy(&vbDatei_dbd[lAnfang], vbDatenDatei, ulBytes_Datendatei);
                  liBytes_File.LowPart += lSumDifferenz;

                  VMFrei(vbDatei_Crypt); vbDatei_Crypt = nullptr;
                  if(!EnCryptDatei(vbDatei_dbd, vbDatei_Crypt, liBytes_File)) ucInfo = DB_CRYPTFEHLER;
                  else SchreibeDatei(hDatei, vbDatei_Crypt, liBytes_File.LowPart, 0, ucInfo);
                  VMFrei(vbDatei_dbd); if(vbDatei_Crypt) VMFrei(vbDatei_Crypt);
                }
              }
              else VMFrei(vbDatei_dbd);
            }
            else SchreibeDatei(hDatei, vbDatenDatei, ulBytes_Datendatei, lAnfang, ucInfo);
						VMFrei(vbDatenDatei);
          }
          else ucInfo = DB_DATEIFEHLER;
        }
        else{
          if(GetFileSizeEx(hDatei, &liBytes_File)){
            if(vstTabellen[stDSAndern.ucTabelle].ucAttribute & AT_CRYPT){
              VMBLOCK vbDatei_dbd = VMBlock(liBytes_File.LowPart);
              if(!LeseDatei(hDatei, vbDatei_dbd, liBytes_File.LowPart, 0, ucInfo)){
                VMBLOCK vbDatei_Crypt = nullptr;
                if(!DeCryptDatei(vbDatei_dbd, vbDatei_Crypt, liBytes_File)){
                  VMFrei(vbDatei_dbd); if(vbDatei_Crypt) VMFrei(vbDatei_Crypt); ucInfo = DB_CRYPTFEHLER;
                }
                else{
                  liBytes_File.LowPart += lSumDifferenz;
                  vbDateiBuffer = VMBlock(liBytes_File.LowPart);
                  MemCopy(vbDateiBuffer, vbDatei_Crypt, liBytes_File.LowPart); VMFrei(vbDatei_Crypt);
                  MemCopy(&vbDateiBuffer[lAnfang], vbDatenDatei, ulBytes_Datendatei);

                  VMFrei(vbDatei_dbd); vbDatei_dbd = nullptr;
                  if(!EnCryptDatei(vbDateiBuffer, vbDatei_dbd, liBytes_File)){
                    VMFrei(vbDateiBuffer); if(vbDatei_dbd) VMFrei(vbDatei_dbd); ucInfo = DB_CRYPTFEHLER;
                  }
                  else{
                    CloseHandle(hDatei);
                    if(INVALID_HANDLE_VALUE != (hDatei = CreateFile(vstTabellen[stDSAndern.ucTabelle].vbDateiName_dbd, GENERIC_WRITE, 0, NULL, TRUNCATE_EXISTING,
                                                                    FILE_FLAG_OVERLAPPED | FILE_ATTRIBUTE_ARCHIVE | FILE_FLAG_WRITE_THROUGH, NULL))){
                      SchreibeDatei(hDatei, vbDatei_dbd, liBytes_File.LowPart, 0, ucInfo);
                      VMFrei(vbDatenDatei);
                    }
                    else ucInfo = DB_DATEIFEHLER;
                    VMFrei(vbDatei_dbd);
                  }
                  VMFrei(vbDateiBuffer); vbDateiBuffer = nullptr;
                }
              }
              else{ VMFrei(vbDatei_dbd); ucInfo = DB_DATEIFEHLER; }
            }
            else{
              liBytes_File.LowPart += lSumDifferenz;
              vbDateiBuffer = VMBlock(liBytes_File.LowPart);
              if(!LeseDatei(hDatei, vbDateiBuffer, liBytes_File.LowPart, 0, ucInfo)){
                MemCopy(&vbDateiBuffer[lAnfang], vbDatenDatei, ulBytes_Datendatei);
                CloseHandle(hDatei);
                if(INVALID_HANDLE_VALUE != (hDatei = CreateFile(vstTabellen[stDSAndern.ucTabelle].vbDateiName_dbd, GENERIC_WRITE, 0, NULL, TRUNCATE_EXISTING,
                                                                FILE_FLAG_OVERLAPPED | FILE_ATTRIBUTE_ARCHIVE | FILE_FLAG_WRITE_THROUGH, NULL))){
                  SchreibeDatei(hDatei, vbDateiBuffer, liBytes_File.LowPart, 0, ucInfo);
                  VMFrei(vbDatenDatei);
                }
                else ucInfo = DB_DATEIFEHLER;
              }
              else ucInfo = DB_DATEIFEHLER;
              VMFrei(vbDateiBuffer); vbDateiBuffer = nullptr;
            }
          }
          else ucInfo = DB_DATEIFEHLER;
        }
				CloseHandle(hDatei); hDatei = nullptr;
      }
      else ucInfo = DB_DATEIFEHLER;

      if(ucInfo){
        if(hDatei) CloseHandle(hDatei); if(vbDateiBuffer){ VMFrei(vbDateiBuffer); vbDateiBuffer = nullptr; }
        if(--cVersuche == 0){
          BYTE ucFehlercode = ucInfo; VMBLOCK vbBuffer;
          COStringA asEintrag(cDBEngine); asEintrag += "DatenSatzSchreibenAndern /Fehlerstelle: 18 - ";
          asEintrag += cKeinSchreibzugriff; asEintrag += vstTabellen[stDSAndern.ucTabelle].vbDateiName_dbd;
          FehlerEintrag(pBasisServer->asName, asEintrag.c_Str(), ucInfo);

          VMFrei(vbDatenDatei);
          vbBuffer = VMBlock(lIndexPosition); lIndexPointer = 0;
          DatenSatzRollback(stDSAndern, lIndexPointer, vbBuffer, ucInfo);

          if(INVALID_HANDLE_VALUE != (hDatei = CreateFile(vstTabellen[stDSAndern.ucTabelle].vbDateiName_dbi, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING,
                                                          FILE_FLAG_OVERLAPPED | FILE_ATTRIBUTE_ARCHIVE | FILE_FLAG_WRITE_THROUGH, NULL))){
            if(GetFileSizeEx(hDatei, &liBytes_File)){
              if(vstTabellen[stDSAndern.ucTabelle].ucAttribute & AT_CRYPT){
                VMBLOCK vbDatei_dbi = VMBlock(liBytes_File.LowPart);
                if(!LeseDatei(hDatei, vbDatei_dbi, liBytes_File.LowPart, 0, ucInfo)){

                  VMBLOCK vbDatei_Crypt = nullptr;
                  if(!DeCryptDatei(vbDatei_dbi, vbDatei_Crypt, liBytes_File)){
                    VMFrei(vbDatei_dbi); if(vbDatei_Crypt) VMFrei(vbDatei_Crypt); ucInfo = DB_CRYPTFEHLER;
                  }
                  else{
                    MemCopy(&vbDatei_Crypt[liBytes_File.LowPart - lIndexPosition], vbBuffer, lIndexPosition);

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
              else SchreibeDatei(hDatei, vbBuffer, lIndexPosition, liBytes_File.LowPart - lIndexPosition, ucInfo);
            }
            else ucInfo = DB_DATEIFEHLER;
            CloseHandle(hDatei); VMFrei(vbBuffer);
          }
          else ucInfo = DB_DATEIFEHLER;

          if(ucInfo){
            if(hDatei != INVALID_HANDLE_VALUE) CloseHandle(hDatei);
            VMFrei(vbBuffer);
            COStringA asEintrag(cDBEngine); asEintrag += "DatenSatzSchreibenAndern /Fehlerstelle: 19 - Datei: ";
            asEintrag += vstTabellen[stDSAndern.ucTabelle].vbDateiName_dbi; asEintrag += " NICHT erfolgreich zurück gesetzt"; FehlerEintrag(pBasisServer->asName, asEintrag.c_Str(), ucInfo);
            return ucInfo;
          }
          asEintrag = cDBEngine; asEintrag += "DatenSatzSchreibenAndern /Fehlerstelle: 20 - Datei: ";
          asEintrag += vstTabellen[stDSAndern.ucTabelle].vbDateiName_dbi; asEintrag += " erfolgreich zurück gesetzt"; FehlerEintrag(pBasisServer->asName, asEintrag.c_Str(), ucInfo);
          ucInfo = ucFehlercode; return ucInfo;
        }
        Sleep(1000);
      }
    }
    while(ucInfo);
  }

  if(stDSAndern.bSortierAnderung){
    void* pvDatensatz; void* pvAnfugen;
    if(stDSAndern.pvEinfugenDS == stDSAndern.pvLoschenDS || stDSAndern.pvEinfugenDS == stDSAndern.pvDatenSatz) pvAnfugen = stDSAndern.pvDatenSatz;
    else{
      if(!stDSAndern.pvEinfugenDS) pvAnfugen = vstTabellen[stDSAndern.ucTabelle].vlTabelle->ToBegin(vstTabellen[stDSAndern.ucTabelle].vlTabelle->Element(stDSAndern.pvDatenSatz));
      else{
        pvDatensatz = stDSAndern.pvEinfugenDS; vstTabellen[stDSAndern.ucTabelle].vlTabelle->NextElement(pvDatensatz);
        pvAnfugen = vstTabellen[stDSAndern.ucTabelle].vlTabelle->Insert(pvDatensatz, stDSAndern.pvEinfugenDS, vstTabellen[stDSAndern.ucTabelle].vlTabelle->Element(stDSAndern.pvDatenSatz));
      }

      vstTabellen[stDSAndern.ucTabelle].vlTabelle->DeleteElement(stDSAndern.pvDatenSatz, stDSAndern.pvLoschenDS, false);
    }

    if(vstTabellen[stDSAndern.ucTabelle].ucWurzeln){
      BYTE ucWurzel = 0, ucBSTSpalte = BSTSpalte(stDSAndern.ucTabelle, ucWurzel);
      if(!ucWurzel && !ucBSTSpalte){
        if(!stDSAndern.pvEinfugenDS || FeldVergleich(vstTabellen[stDSAndern.ucTabelle].vucStatusSpalten[ucBSTSpalte],
          ((STDBSatz*)vstTabellen[stDSAndern.ucTabelle].vlTabelle->Element(pvAnfugen))->vstDBFelder[ucBSTSpalte].stFeld,
                                                     ((STDBSatz*)vstTabellen[stDSAndern.ucTabelle].vlTabelle->Element(stDSAndern.pvEinfugenDS))->vstDBFelder[ucBSTSpalte].stFeld)){
          pvDatensatz = pvAnfugen; vstTabellen[stDSAndern.ucTabelle].vlTabelle->NextElement(pvDatensatz);
          if(!pvDatensatz || FeldVergleich(vstTabellen[stDSAndern.ucTabelle].vucStatusSpalten[ucBSTSpalte],
            ((STDBSatz*)vstTabellen[stDSAndern.ucTabelle].vlTabelle->Element(pvAnfugen))->vstDBFelder[ucBSTSpalte].stFeld,
                                           ((STDBSatz*)vstTabellen[stDSAndern.ucTabelle].vlTabelle->Element(pvDatensatz))->vstDBFelder[ucBSTSpalte].stFeld))
            BSTAnfugen(stDSAndern.ucTabelle, ucBSTSpalte, vstTabellen[stDSAndern.ucTabelle].vpstWurzel[ucWurzel], pvAnfugen);
          else{
            STBaumKnoten* stBaumKnoten = (STBaumKnoten*)BSTSuchEinfugen(stDSAndern.ucTabelle, ucBSTSpalte, vstTabellen[stDSAndern.ucTabelle].vpstWurzel[ucWurzel],
              ((STDBSatz*)vstTabellen[stDSAndern.ucTabelle].vlTabelle->Element(pvDatensatz))->vstDBFelder[ucBSTSpalte].stFeld);
            stBaumKnoten->pvDatenSatz = pvAnfugen;
          }
        }
        else if(stDSAndern.pvEinfugenDS == stDSAndern.pvDatenSatz)
          BSTAnfugen(stDSAndern.ucTabelle, ucBSTSpalte, vstTabellen[stDSAndern.ucTabelle].vpstWurzel[ucWurzel], pvAnfugen);

        if(stDSAndern.vbWurzeln[ucWurzel]){
          if(!stDSAndern.pvLoschenDS || FeldVergleich(vstTabellen[stDSAndern.ucTabelle].vucStatusSpalten[ucBSTSpalte],
            ((STDBSatz*)vstTabellen[stDSAndern.ucTabelle].vlTabelle->Element(stDSAndern.pvLoschenDS))->vstDBFelder[ucBSTSpalte].stFeld, stDSAndern.vpstFelderAlt[ucBSTSpalte])){
            pvDatensatz = stDSAndern.pvLoschenDS;
            if(pvDatensatz) vstTabellen[stDSAndern.ucTabelle].vlTabelle->NextElement(pvDatensatz);
            if(!pvDatensatz || FeldVergleich(vstTabellen[stDSAndern.ucTabelle].vucStatusSpalten[ucBSTSpalte],
              ((STDBSatz*)vstTabellen[stDSAndern.ucTabelle].vlTabelle->Element(pvDatensatz))->vstDBFelder[ucBSTSpalte].stFeld, stDSAndern.vpstFelderAlt[ucBSTSpalte])){
              BSTLoschen(stDSAndern.ucTabelle, ucWurzel, stDSAndern.vpstVorherigerKt[ucWurzel], stDSAndern.vcKnoten[ucWurzel]);
            }
            else{
              if(!stDSAndern.vcKnoten[ucWurzel]) vstTabellen[stDSAndern.ucTabelle].vpstWurzel[ucWurzel]->pvDatenSatz = pvDatensatz;
              else if(stDSAndern.vcKnoten[ucWurzel] < 0) stDSAndern.vpstVorherigerKt[ucWurzel]->pstLinks->pvDatenSatz = pvDatensatz;
              else stDSAndern.vpstVorherigerKt[ucWurzel]->pstRechts->pvDatenSatz = pvDatensatz;
            }
          }
        }
        ucWurzel++;
      }
      while(ucWurzel < vstTabellen[stDSAndern.ucTabelle].ucWurzeln){
        BSTAnfugen(stDSAndern.ucTabelle, BSTSpalte(stDSAndern.ucTabelle, ucWurzel), vstTabellen[stDSAndern.ucTabelle].vpstWurzel[ucWurzel], pvAnfugen);
        if(stDSAndern.vbWurzeln[ucWurzel]) BSTLoschen(stDSAndern.ucTabelle, ucWurzel, stDSAndern.vpstVorherigerKt[ucWurzel], stDSAndern.vcKnoten[ucWurzel]);
        ucWurzel++;
      }
      VMFrei(stDSAndern.vbWurzeln); VMFrei(stDSAndern.vcKnoten); VMFrei(stDSAndern.vpstVorherigerKt);
    }
  }
  return ucInfo;
}
//------------------------------------------------------------------------------------------------------------------------------------------
#ifndef HCORE
void __vectorcall COBasisServer::DatensatzBackup(_In_ STDSAndern& stDSAndern, _Inout_ BYTE& ucInfo)
{
  BYTE ucByte = CS_DBDATENSATZANDERN, ucSpalte; ULONG ulByte; USHORT usByte;
  VMBLOCK vbDSAndern = VMBlockS(vmServer, stDSAndern.ulBytes + 5);
  stDSAndern.ucBackup = 1;
  MemCopy(vbDSAndern, &stDSAndern.ulBytes, BY_ULONG); stDSAndern.ulBytes = BY_ULONG;
  MemCopy(&vbDSAndern[stDSAndern.ulBytes], &ucByte, BY_BYTE); stDSAndern.ulBytes++;
  MemCopy(&vbDSAndern[stDSAndern.ulBytes], &stDSAndern.ucBackup, BY_BYTE); stDSAndern.ulBytes++;
  MemCopy(&vbDSAndern[stDSAndern.ulBytes], &stDSAndern.ucTabelle, BY_BYTE); stDSAndern.ulBytes++;
  for(ucSpalte = 0; ucSpalte < vstTabellen[stDSAndern.ucTabelle].ucSpalten; ucSpalte++){
    switch(FeldTyp(vstTabellen[stDSAndern.ucTabelle].vucStatusSpalten[ucSpalte])){
      case FT_SHORTSTR:
				ucByte = (BYTE)stDSAndern.vpstFelderAlt[ucSpalte].ulLange; MemCopy(&vbDSAndern[stDSAndern.ulBytes], &ucByte, BY_BYTE); stDSAndern.ulBytes++;
        MemCopy(&vbDSAndern[stDSAndern.ulBytes], stDSAndern.vpstFelderAlt[ucSpalte].vbWert, stDSAndern.vpstFelderAlt[ucSpalte].ulLange);
        stDSAndern.ulBytes += stDSAndern.vpstFelderAlt[ucSpalte].ulLange;
        break;
      case FT_VIDEO:
      case FT_AUDIO:
      case FT_DOCUMENT:
      case FT_BIGIMAGE:
      case FT_MEMOSTR:
      case FT_LONGSTR:
      case FT_SMALLIMAGE: break;
      default:
				MemCopy(&vbDSAndern[stDSAndern.ulBytes], stDSAndern.vpstFelderAlt[ucSpalte].vbWert, stDSAndern.vpstFelderAlt[ucSpalte].ulLange);
        stDSAndern.ulBytes += stDSAndern.vpstFelderAlt[ucSpalte].ulLange;
    }
  }

  for(ucSpalte = 0; ucSpalte < vstTabellen[stDSAndern.ucTabelle].ucSpalten; ucSpalte++){
    if(stDSAndern.vpstFelder[ucSpalte].vbWert){
      MemCopy(&vbDSAndern[stDSAndern.ulBytes], &ucSpalte, BY_BYTE); stDSAndern.ulBytes++;
      switch(FeldTyp(vstTabellen[stDSAndern.ucTabelle].vucStatusSpalten[ucSpalte])){
        case FT_SHORTSTR:
					ucByte = (BYTE)stDSAndern.vpstFelder[ucSpalte].ulLange; MemCopy(&vbDSAndern[stDSAndern.ulBytes], &ucByte, BY_BYTE); stDSAndern.ulBytes++;
          MemCopy(&vbDSAndern[stDSAndern.ulBytes], stDSAndern.vpstFelder[ucSpalte].vbWert, stDSAndern.vpstFelder[ucSpalte].ulLange);
          stDSAndern.ulBytes += stDSAndern.vpstFelder[ucSpalte].ulLange;
          break;
        case FT_MEMOSTR:
					usByte = (USHORT)stDSAndern.vpstFelder[ucSpalte].ulLange; MemCopy(&vbDSAndern[stDSAndern.ulBytes], &usByte, BY_USHORT); stDSAndern.ulBytes += BY_USHORT;
          MemCopy(&vbDSAndern[stDSAndern.ulBytes], stDSAndern.vpstFelder[ucSpalte].vbWert, stDSAndern.vpstFelder[ucSpalte].ulLange);
          stDSAndern.ulBytes += stDSAndern.vpstFelder[ucSpalte].ulLange;
          break;
        case FT_SMALLIMAGE:
					if(!stDSAndern.vpstFelder[ucSpalte].ulLange){
						MemCopy(&vbDSAndern[stDSAndern.ulBytes], &stDSAndern.vpstFelder[ucSpalte].ulLange, BY_USHORT); stDSAndern.ulBytes += BY_USHORT;
					}
          else{
            usByte = (USHORT)stDSAndern.vpstFelder[ucSpalte].ulLange + *(PUSHORT)stDSAndern.vpstFelder[ucSpalte].vbWert;
            MemCopy(&vbDSAndern[stDSAndern.ulBytes], &usByte, BY_USHORT); stDSAndern.ulBytes += BY_USHORT;
            MemCopy(&vbDSAndern[stDSAndern.ulBytes], stDSAndern.vpstFelder[ucSpalte].vbWert, usByte);
            stDSAndern.ulBytes += usByte;
          }
          break;
        case FT_VIDEO:
        case FT_AUDIO:
        case FT_DOCUMENT:
        case FT_BIGIMAGE:
        case FT_LONGSTR:
					if(!stDSAndern.vpstFelder[ucSpalte].ulLange){
						MemCopy(&vbDSAndern[stDSAndern.ulBytes], &stDSAndern.vpstFelder[ucSpalte].ulLange, BY_ULONG); stDSAndern.ulBytes += BY_ULONG;
					}
          else{
            ulByte = stDSAndern.vpstFelder[ucSpalte].ulLange + *(PULONG)stDSAndern.vpstFelder[ucSpalte].vbWert;
            MemCopy(&vbDSAndern[stDSAndern.ulBytes], &ulByte, BY_ULONG); stDSAndern.ulBytes += BY_ULONG;
            MemCopy(&vbDSAndern[stDSAndern.ulBytes], stDSAndern.vpstFelder[ucSpalte].vbWert, ulByte);
            stDSAndern.ulBytes += ulByte;
          } break;
        default:
					MemCopy(&vbDSAndern[stDSAndern.ulBytes], stDSAndern.vpstFelder[ucSpalte].vbWert, stDSAndern.vpstFelder[ucSpalte].ulLange);
          stDSAndern.ulBytes += stDSAndern.vpstFelder[ucSpalte].ulLange;
      }
    }
  }
  if(!AnderungBackup(vbDSAndern)) AnderungRollback(stDSAndern, ucInfo);
  else stDSAndern.ucBackup = 0;
}
#endif
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::DatenSatzRollback(_In_ STDSAndern& stDSAndern, _Inout_ long& lBufferPointer, _In_ char* pcBuffer, _Inout_ BYTE& ucInfo)
{
  long lDifferenz = 0, lSumDifferenz = 0;
  for(BYTE ucSpalte = 0; ucSpalte < vstTabellen[stDSAndern.ucTabelle].ucSpalten; ucSpalte++){
    if(stDSAndern.vpstRollbackFelder[ucSpalte].vbWert){
      if(!stDSAndern.vpstRollbackFelder[ucSpalte].ulLange){ VMFrei(vmDBFelder, _Datenfeld_Andern.vbWert); _Datenfeld_Andern.vbWert = nullptr; }
      lDifferenz = stDSAndern.vpstRollbackFelder[ucSpalte].ulLange - _Datenfeld_Andern.ulLange;
      if(stDSAndern.vpstRollbackFelder[ucSpalte].ulLange){
        VMBLOCK vbExterneDatei, vbEndung_alt, vbEndung_neu; ULONG ulBytes; char cVersuche; HANDLE hDatei;
        switch(FeldTyp(vstTabellen[stDSAndern.ucTabelle].vucStatusSpalten[ucSpalte])){
          case FT_VIDEO:
          case FT_AUDIO:
          case FT_DOCUMENT:
          case FT_BIGIMAGE:
          case FT_LONGSTR:
						vbEndung_alt = VMBlock(*(PBYTE)&stDSAndern.vpstRollbackFelder[ucSpalte].vbWert[4] + 1);
            vbEndung_alt[*(PBYTE)&stDSAndern.vpstRollbackFelder[ucSpalte].vbWert[4]] = 0;
            MemCopy(vbEndung_alt, &stDSAndern.vpstRollbackFelder[ucSpalte].vbWert[stDSAndern.vpstRollbackFelder[ucSpalte].ulLange
                    - *(PBYTE)&stDSAndern.vpstRollbackFelder[ucSpalte].vbWert[4]], *(PBYTE)&stDSAndern.vpstRollbackFelder[ucSpalte].vbWert[4]);
            vbEndung_neu = VMBlock(*(PBYTE)&_Datenfeld_Andern.vbWert[4] + 1); vbEndung_neu[*(PBYTE)&_Datenfeld_Andern.vbWert[4]] = 0;
            MemCopy(vbEndung_neu, &_Datenfeld_Andern.vbWert[_Datenfeld_Andern.ulLange - *(PBYTE)&_Datenfeld_Andern.vbWert[4]], *(PBYTE)&_Datenfeld_Andern.vbWert[4]);

            if(StrCompare(vbEndung_alt, *(PBYTE)&stDSAndern.vpstRollbackFelder[ucSpalte].vbWert[4], vbEndung_neu, *(PBYTE)&_Datenfeld_Andern.vbWert[4])){
              ulBytes = vasExternDateipfad->Length() + 22 + *(PBYTE)&_Datenfeld_Andern.vbWert[4];

              vbExterneDatei = VMBlock(ulBytes--); vbExterneDatei[ulBytes] = 0;
              MemCopy(vbExterneDatei, vasExternDateipfad->c_Str(), vasExternDateipfad->Length());
              MemCopy(&vbExterneDatei[vasExternDateipfad->Length()], &_Datenfeld_Andern.vbWert[5], *(PBYTE)&_Datenfeld_Andern.vbWert[4] + 21);

              cVersuche = 4;
              do{
                if(!DeleteFile(vbExterneDatei)){
                  ucInfo = DB_DATEIFEHLER;
                  if(--cVersuche == 0){
                    COStringA asEintrag(cDBEngine); asEintrag += "DatenSatzRollbackAndern /Fehlerstelle: 1 - ";
                    asEintrag += cKeinLoschzugriff; asEintrag += vbExterneDatei; asEintrag += " - Manuelles löschen erforderlich";
                    FehlerEintrag(pBasisServer->asName, asEintrag.c_Str(), ucInfo); ucInfo = 0;
                  }
                  Sleep(1000);
                }
                else ucInfo = DB_KEINFEHLER;
              }
              while(ucInfo);
              VMFrei(vbExterneDatei);
            }
            VMFrei(vbEndung_alt); VMFrei(vbEndung_neu);

            VMFreiS(vmDBFelder, _Datenfeld_Andern.vbWert);
            _Datenfeld_Andern.vbWert = VMBlockS(vmDBFelder, stDSAndern.vpstRollbackFelder[ucSpalte].ulLange
                                                + *(PULONG)stDSAndern.vpstRollbackFelder[ucSpalte].vbWert);
            MemCopy(_Datenfeld_Andern.vbWert, stDSAndern.vpstRollbackFelder[ucSpalte].vbWert, stDSAndern.vpstRollbackFelder[ucSpalte].ulLange
                    + *(PULONG)stDSAndern.vpstRollbackFelder[ucSpalte].vbWert);

            ulBytes = vasExternDateipfad->Length() + *(PBYTE)&stDSAndern.vpstRollbackFelder[ucSpalte].vbWert[4] + 22;
            vbExterneDatei = VMBlock(ulBytes--); vbExterneDatei[ulBytes] = 0;
            MemCopy(vbExterneDatei, vasExternDateipfad->c_Str(), vasExternDateipfad->Length());
            MemCopy(&vbExterneDatei[vasExternDateipfad->Length()], &stDSAndern.vpstRollbackFelder[ucSpalte].vbWert[5],
                    *(PBYTE)&stDSAndern.vpstRollbackFelder[ucSpalte].vbWert[4] + 21);
            ulBytes = *(PULONG)stDSAndern.vpstRollbackFelder[ucSpalte].vbWert;

            cVersuche = 4;
            do{
              ucInfo = DB_KEINFEHLER;
              if(INVALID_HANDLE_VALUE != (hDatei = CreateFile(vbExterneDatei, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
                                                              FILE_FLAG_OVERLAPPED | FILE_ATTRIBUTE_ARCHIVE | FILE_FLAG_WRITE_THROUGH, NULL))){
                SchreibeDatei(hDatei, &stDSAndern.vpstRollbackFelder[ucSpalte].vbWert[stDSAndern.vpstRollbackFelder[ucSpalte].ulLange], ulBytes, 0, ucInfo);
                CloseHandle(hDatei);
              }
              else ucInfo = DB_DATEIFEHLER;

              if(ucInfo){
                if(hDatei != INVALID_HANDLE_VALUE) CloseHandle(hDatei);
                if(--cVersuche == 0){
                  COStringA asEintrag(cDBEngine); asEintrag += "DatenSatzRollbackAndern /Fehlerstelle: 2 - ";
                  asEintrag += cKeinSchreibzugriff; asEintrag += vbExterneDatei; FehlerEintrag(pBasisServer->asName, asEintrag.c_Str(), ucInfo);
                  ucInfo = 0;
                }
                Sleep(1000);
              }
            }
            while(ucInfo);
            VMFrei(vbExterneDatei); break;
          case FT_SMALLIMAGE:
						vbEndung_alt = VMBlock(*(PBYTE)&stDSAndern.vpstRollbackFelder[ucSpalte].vbWert[2] + 1);
            vbEndung_alt[*(PBYTE)&stDSAndern.vpstRollbackFelder[ucSpalte].vbWert[2]] = 0;
            MemCopy(vbEndung_alt, &stDSAndern.vpstRollbackFelder[ucSpalte].vbWert[stDSAndern.vpstRollbackFelder[ucSpalte].ulLange
                    - *(PBYTE)&stDSAndern.vpstRollbackFelder[ucSpalte].vbWert[2]], *(PBYTE)&stDSAndern.vpstRollbackFelder[ucSpalte].vbWert[2]);
            vbEndung_neu = VMBlock(*(PBYTE)&_Datenfeld_Andern.vbWert[2] + 1); vbEndung_neu[*(PBYTE)&_Datenfeld_Andern.vbWert[2]] = 0;
            MemCopy(vbEndung_neu, &_Datenfeld_Andern.vbWert[_Datenfeld_Andern.ulLange - *(PBYTE)&_Datenfeld_Andern.vbWert[2]], *(PBYTE)&_Datenfeld_Andern.vbWert[2]);

            if(StrCompare(vbEndung_alt, *(PBYTE)&stDSAndern.vpstRollbackFelder[ucSpalte].vbWert[2], vbEndung_neu, *(PBYTE)&_Datenfeld_Andern.vbWert[2])){
              ulBytes = vasExternDateipfad->Length() + 22 + *(PBYTE)&_Datenfeld_Andern.vbWert[2];

              vbExterneDatei = VMBlock(ulBytes--); vbExterneDatei[ulBytes] = 0;
              MemCopy(vbExterneDatei, vasExternDateipfad->c_Str(), vasExternDateipfad->Length());
              MemCopy(&vbExterneDatei[vasExternDateipfad->Length()], &_Datenfeld_Andern.vbWert[3], *(PBYTE)&_Datenfeld_Andern.vbWert[2] + 21);

              cVersuche = 4;
              do{
                if(!DeleteFile(vbExterneDatei)){
                  ucInfo = DB_DATEIFEHLER;
                  if(--cVersuche == 0){
                    COStringA asEintrag(cDBEngine); asEintrag += "DatenSatzRollbackAndern /Fehlerstelle: 3 - ";
                    asEintrag += cKeinLoschzugriff; asEintrag += vbExterneDatei; asEintrag += " - Manuelles löschen erforderlich";
                    FehlerEintrag(pBasisServer->asName, asEintrag.c_Str(), ucInfo); ucInfo = 0;
                  }
                  Sleep(1000);
                }
                else ucInfo = DB_KEINFEHLER;
              }
              while(ucInfo);
              VMFrei(vbExterneDatei);
            }
            VMFrei(vbEndung_alt); VMFrei(vbEndung_neu);

            VMFreiS(vmDBFelder, _Datenfeld_Andern.vbWert);
            _Datenfeld_Andern.vbWert = VMBlockS(vmDBFelder, stDSAndern.vpstRollbackFelder[ucSpalte].ulLange
                                                + *(PUSHORT)stDSAndern.vpstRollbackFelder[ucSpalte].vbWert);
            MemCopy(_Datenfeld_Andern.vbWert, stDSAndern.vpstRollbackFelder[ucSpalte].vbWert, stDSAndern.vpstRollbackFelder[ucSpalte].ulLange
                    + *(PUSHORT)stDSAndern.vpstRollbackFelder[ucSpalte].vbWert);

            ulBytes = vasExternDateipfad->Length() + *(PBYTE)&stDSAndern.vpstRollbackFelder[ucSpalte].vbWert[2] + 22;
            vbExterneDatei = VMBlock(ulBytes--); vbExterneDatei[ulBytes] = 0;
            MemCopy(vbExterneDatei, vasExternDateipfad->c_Str(), vasExternDateipfad->Length());
            MemCopy(&vbExterneDatei[vasExternDateipfad->Length()], &stDSAndern.vpstRollbackFelder[ucSpalte].vbWert[3],
                    *(PBYTE)&stDSAndern.vpstRollbackFelder[ucSpalte].vbWert[2] + 21);
            ulBytes = *(PUSHORT)stDSAndern.vpstRollbackFelder[ucSpalte].vbWert;

            cVersuche = 4;
            do{
              ucInfo = DB_KEINFEHLER;
              if(INVALID_HANDLE_VALUE != (hDatei = CreateFile(vbExterneDatei, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
                                                              FILE_FLAG_OVERLAPPED | FILE_ATTRIBUTE_ARCHIVE | FILE_FLAG_WRITE_THROUGH, NULL))){
                SchreibeDatei(hDatei, &stDSAndern.vpstRollbackFelder[ucSpalte].vbWert[stDSAndern.vpstRollbackFelder[ucSpalte].ulLange], ulBytes, 0, ucInfo);
                CloseHandle(hDatei);
              }
              else ucInfo = DB_DATEIFEHLER;

              if(ucInfo){
                if(hDatei != INVALID_HANDLE_VALUE) CloseHandle(hDatei);
                if(--cVersuche == 0){
                  COStringA asEintrag(cDBEngine); asEintrag += "DatenSatzRollbackAndern /Fehlerstelle: 4 - ";
                  asEintrag += cKeinSchreibzugriff; asEintrag += vbExterneDatei; FehlerEintrag(pBasisServer->asName, asEintrag.c_Str(), ucInfo);
                  ucInfo = 0;
                }
                Sleep(1000);
              }
            }
            while(ucInfo);
            VMFrei(vbExterneDatei); break;
          default:
						VMFreiS(vmDBFelder, _Datenfeld_Andern.vbWert);
            _Datenfeld_Andern.vbWert = VMBlockS(vmDBFelder, stDSAndern.vpstRollbackFelder[ucSpalte].ulLange);
            MemCopy(_Datenfeld_Andern.vbWert, stDSAndern.vpstRollbackFelder[ucSpalte].vbWert, stDSAndern.vpstRollbackFelder[ucSpalte].ulLange);
        }
      }
      _Datenfeld_Andern.ulLange = stDSAndern.vpstRollbackFelder[ucSpalte].ulLange;
      _Datensatz_Andern->vstDBFelder[ucSpalte].ucTTL = 10;

      if(ucSpalte != vstTabellen[stDSAndern.ucTabelle].ucSpalten - 1){
        for(BYTE ucSpalte_1 = ucSpalte + 1; ucSpalte_1 < vstTabellen[stDSAndern.ucTabelle].ucSpalten; ucSpalte_1++){
          _Datensatz_Andern->vstDBFelder[ucSpalte_1].lPosition += lDifferenz;
          if(pcBuffer){ MemCopy(&pcBuffer[lBufferPointer], &_Datensatz_Andern->vstDBFelder[ucSpalte_1].lPosition, BY_LONG); lBufferPointer += BY_LONG; }
        }
      }
      lSumDifferenz += lDifferenz; lDifferenz = 0;
    }
  }
  PositionAndern(stDSAndern.ucTabelle, _Datensatz_Andern->ulNummer, lSumDifferenz, lBufferPointer, pcBuffer);
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::AnderungRollback(_In_ STDSAndern& stDSAndern, _Inout_ BYTE& ucInfo)
{
  if(stDSAndern.ulBytes == 2) return;
  BYTE ucInfo_Rollback = ucInfo; ucInfo = 0;
  STDSAndern stDSAndern_1; stDSAndern_1.ucBackup = 0; BYTE ucSpalte;
#ifndef HCORE
  if(BDoppel && !stDSAndern.ucBackup){
    stDSAndern_1.ucBackup = 1; stDSAndern_1.ucTabelle = stDSAndern.ucTabelle;
    stDSAndern_1.ulBytes = 2; stDSAndern_1.bSortierAnderung = false;
    stDSAndern_1.pvEinfugenDS = stDSAndern_1.pvLoschenDS = nullptr;
    stDSAndern_1.vpstRollbackFelder = NULL;
    stDSAndern_1.vpstFelderAlt = (STFeld*)VMBlock(BY_STFeld * vstTabellen[stDSAndern_1.ucTabelle].ucSpalten);
    stDSAndern_1.vpstFelder = (STFeld*)VMBlock(BY_STFeld * vstTabellen[stDSAndern_1.ucTabelle].ucSpalten);
    for(ucSpalte = 0; ucSpalte < vstTabellen[stDSAndern_1.ucTabelle].ucSpalten; ucSpalte++) stDSAndern_1.vpstFelder[ucSpalte].vbWert = nullptr;

    for(ucSpalte = 0; ucSpalte < vstTabellen[stDSAndern_1.ucTabelle].ucSpalten; ucSpalte++){
      if(!stDSAndern.vpstFelder[ucSpalte].vbWert){
        stDSAndern_1.vpstFelderAlt[ucSpalte].ulLange = stDSAndern.vpstFelderAlt[ucSpalte].ulLange;
        stDSAndern_1.vpstFelderAlt[ucSpalte].vbWert = VMBlock(stDSAndern_1.vpstFelderAlt[ucSpalte].ulLange);
        MemCopy(stDSAndern_1.vpstFelderAlt[ucSpalte].vbWert, stDSAndern.vpstFelderAlt[ucSpalte].vbWert, stDSAndern_1.vpstFelderAlt[ucSpalte].ulLange);
        stDSAndern_1.ulBytes += stDSAndern.vpstFelderAlt[ucSpalte].ulLange;
        if(FeldTyp(vstTabellen[stDSAndern_1.ucTabelle].vucStatusSpalten[ucSpalte]) == FT_SHORTSTR) stDSAndern_1.ulBytes++;

      }
      else{
        switch(FeldTyp(vstTabellen[stDSAndern_1.ucTabelle].vucStatusSpalten[ucSpalte])){
          case FT_SHORTSTR:
						stDSAndern_1.vpstFelderAlt[ucSpalte].ulLange = stDSAndern.vpstFelder[ucSpalte].ulLange; stDSAndern_1.ulBytes++;
            stDSAndern_1.vpstFelderAlt[ucSpalte].vbWert = VMBlock(stDSAndern_1.vpstFelderAlt[ucSpalte].ulLange);
            MemCopy(stDSAndern_1.vpstFelderAlt[ucSpalte].vbWert, stDSAndern.vpstFelder[ucSpalte].vbWert, stDSAndern_1.vpstFelderAlt[ucSpalte].ulLange);
            stDSAndern_1.ulBytes += stDSAndern_1.vpstFelderAlt[ucSpalte].ulLange;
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
						stDSAndern_1.vpstFelderAlt[ucSpalte].ulLange = stDSAndern.vpstFelder[ucSpalte].ulLange;
            stDSAndern_1.vpstFelderAlt[ucSpalte].vbWert = VMBlock(stDSAndern_1.vpstFelderAlt[ucSpalte].ulLange);
            MemCopy(stDSAndern_1.vpstFelderAlt[ucSpalte].vbWert, stDSAndern.vpstFelder[ucSpalte].vbWert, stDSAndern_1.vpstFelderAlt[ucSpalte].ulLange);
            stDSAndern_1.ulBytes += stDSAndern_1.vpstFelderAlt[ucSpalte].ulLange;
						break;
        }
      }
    }

    for(ucSpalte = 0; ucSpalte < vstTabellen[stDSAndern_1.ucTabelle].ucSpalten; ucSpalte++){
      if(stDSAndern.vpstFelder[ucSpalte].vbWert){
        stDSAndern_1.ulBytes++;
        switch(FeldTyp(vstTabellen[stDSAndern_1.ucTabelle].vucStatusSpalten[ucSpalte])){
          case FT_SHORTSTR:
						stDSAndern_1.vpstFelder[ucSpalte].ulLange = stDSAndern.vpstRollbackFelder[ucSpalte].ulLange; stDSAndern_1.ulBytes++;
            if(!stDSAndern_1.vpstFelder[ucSpalte].ulLange) stDSAndern_1.vpstFelder[ucSpalte].vbWert = VMBlock(BY_BYTE);
            else{
              stDSAndern_1.vpstFelder[ucSpalte].vbWert = VMBlock(stDSAndern_1.vpstFelder[ucSpalte].ulLange);
              MemCopy(stDSAndern_1.vpstFelder[ucSpalte].vbWert, stDSAndern.vpstRollbackFelder[ucSpalte].vbWert, stDSAndern_1.vpstFelder[ucSpalte].ulLange);
              stDSAndern_1.ulBytes += stDSAndern_1.vpstFelder[ucSpalte].ulLange;
            } break;
          case FT_MEMOSTR:
						stDSAndern_1.vpstFelder[ucSpalte].ulLange = stDSAndern.vpstRollbackFelder[ucSpalte].ulLange; stDSAndern_1.ulBytes += BY_USHORT;
            if(!stDSAndern_1.vpstFelder[ucSpalte].ulLange) stDSAndern_1.vpstFelder[ucSpalte].vbWert = VMBlock(BY_BYTE);
            else{
              stDSAndern_1.vpstFelder[ucSpalte].vbWert = VMBlock(stDSAndern_1.vpstFelder[ucSpalte].ulLange);
              MemCopy(stDSAndern_1.vpstFelder[ucSpalte].vbWert, stDSAndern.vpstRollbackFelder[ucSpalte].vbWert, stDSAndern_1.vpstFelder[ucSpalte].ulLange);
              stDSAndern_1.ulBytes += stDSAndern_1.vpstFelder[ucSpalte].ulLange;
            } break;
          case FT_SMALLIMAGE:
						stDSAndern_1.vpstFelder[ucSpalte].ulLange = stDSAndern.vpstRollbackFelder[ucSpalte].ulLange; stDSAndern_1.ulBytes += BY_USHORT;
            if(!stDSAndern_1.vpstFelder[ucSpalte].ulLange) stDSAndern_1.vpstFelder[ucSpalte].vbWert = VMBlock(BY_BYTE);
            else{
              stDSAndern_1.vpstFelder[ucSpalte].vbWert = VMBlock(stDSAndern_1.vpstFelder[ucSpalte].ulLange + *(PUSHORT)stDSAndern.vpstRollbackFelder[ucSpalte].vbWert);
              MemCopy(stDSAndern_1.vpstFelder[ucSpalte].vbWert, stDSAndern.vpstRollbackFelder[ucSpalte].vbWert, stDSAndern_1.vpstFelder[ucSpalte].ulLange + *(PUSHORT)stDSAndern.vpstRollbackFelder[ucSpalte].vbWert);
              stDSAndern_1.ulBytes += stDSAndern_1.vpstFelder[ucSpalte].ulLange + *(PUSHORT)stDSAndern.vpstRollbackFelder[ucSpalte].vbWert;
            } break;
          case FT_VIDEO:
          case FT_AUDIO:
          case FT_DOCUMENT:
          case FT_BIGIMAGE:
          case FT_LONGSTR:
						stDSAndern_1.vpstFelder[ucSpalte].ulLange = stDSAndern.vpstRollbackFelder[ucSpalte].ulLange; stDSAndern_1.ulBytes += BY_ULONG;
            if(!stDSAndern_1.vpstFelder[ucSpalte].ulLange) stDSAndern_1.vpstFelder[ucSpalte].vbWert = VMBlock(BY_BYTE);
            else{
              stDSAndern_1.vpstFelder[ucSpalte].vbWert = VMBlock(stDSAndern_1.vpstFelder[ucSpalte].ulLange + *(PULONG)stDSAndern.vpstRollbackFelder[ucSpalte].vbWert);
              MemCopy(stDSAndern_1.vpstFelder[ucSpalte].vbWert, stDSAndern.vpstRollbackFelder[ucSpalte].vbWert, stDSAndern_1.vpstFelder[ucSpalte].ulLange + *(PULONG)stDSAndern.vpstRollbackFelder[ucSpalte].vbWert);
              stDSAndern_1.ulBytes += stDSAndern_1.vpstFelder[ucSpalte].ulLange + *(PULONG)stDSAndern.vpstRollbackFelder[ucSpalte].vbWert;
            } break;
          default:
						stDSAndern_1.vpstFelder[ucSpalte].ulLange = stDSAndern.vpstRollbackFelder[ucSpalte].ulLange;
            stDSAndern_1.vpstFelder[ucSpalte].vbWert = VMBlock(stDSAndern_1.vpstFelder[ucSpalte].ulLange);
            MemCopy(stDSAndern_1.vpstFelder[ucSpalte].vbWert, stDSAndern.vpstRollbackFelder[ucSpalte].vbWert, stDSAndern_1.vpstFelder[ucSpalte].ulLange);
            stDSAndern_1.ulBytes += stDSAndern_1.vpstFelder[ucSpalte].ulLange;
            break;
        }
      }
    }
  }
#endif
  if(stDSAndern.bSortierAnderung){
    for(ucSpalte = 0; ucSpalte <= vstTabellen[stDSAndern.ucTabelle].ucLetztesSortierFeld; ucSpalte++){
      if(stDSAndern.vpstRollbackFelder[ucSpalte].vbWert){
        VMFrei(stDSAndern.vpstFelderAlt[ucSpalte].vbWert);
        stDSAndern.vpstFelderAlt[ucSpalte].ulLange = stDSAndern.vpstFelder[ucSpalte].ulLange;
        stDSAndern.vpstFelderAlt[ucSpalte].vbWert = VMBlock(stDSAndern.vpstFelderAlt[ucSpalte].ulLange);
        MemCopy(stDSAndern.vpstFelderAlt[ucSpalte].vbWert, stDSAndern.vpstFelder[ucSpalte].vbWert, stDSAndern.vpstFelder[ucSpalte].ulLange);
      }
    }
  }

  STFeld* stTempFelder;
  stTempFelder = stDSAndern.vpstFelder;
  stDSAndern.vpstFelder = stDSAndern.vpstRollbackFelder;
  stDSAndern.vpstRollbackFelder = stTempFelder;

  for(BYTE ucSpalte = 0; ucSpalte < vstTabellen[stDSAndern.ucTabelle].ucSpalten; ucSpalte++){
    if(stDSAndern.vpstRollbackFelder[ucSpalte].vbWert){
      VMFreiS(vmServer, stDSAndern.vpstRollbackFelder[ucSpalte].vbWert); stDSAndern.vpstRollbackFelder[ucSpalte].vbWert = nullptr;
      switch(FeldTyp(vstTabellen[stDSAndern.ucTabelle].vucStatusSpalten[ucSpalte])){
        case FT_SMALLIMAGE:
					stDSAndern.vpstFelder[ucSpalte].ulLange += *(PUSHORT)stDSAndern.vpstFelder[ucSpalte].vbWert; break;
        case FT_VIDEO:
        case FT_AUDIO:
        case FT_DOCUMENT:
        case FT_BIGIMAGE:
        case FT_LONGSTR:
					stDSAndern.vpstFelder[ucSpalte].ulLange += *(PULONG)stDSAndern.vpstFelder[ucSpalte].vbWert; break;
      }
    }
  }

  stDSAndern.ucBackup = 1;
  if(stDSAndern.bSortierAnderung) TabelleAndern(stDSAndern, ucInfo);
  else DatenSatzSchreiben(stDSAndern, ucInfo);
  if(stDSAndern_1.ucBackup){
#ifndef HCORE
    if(!ucInfo) DatensatzBackup(stDSAndern_1, ucInfo);
#endif
    FelderLoschen(stDSAndern_1);
  }
  ucInfo = ucInfo_Rollback;
}
//------------------------------------------------------------------------------------------------------------------------------------------