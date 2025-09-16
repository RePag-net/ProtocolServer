/******************************************************************************
MIT License

Copyright(c) 2025 René Pagel

Filename: DSLoschen.cpp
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
void __vectorcall COBasisServer::DBDatenSatzLoschen(COProtokollServer* pRePagServer)
{
  if(pRePagServer->Empfangen()){
    if(!DatenSatzLoschen(pRePagServer)) pRePagServer->SendeOK();
  }
  pRePagServer->Senden();
}
//------------------------------------------------------------------------------------------------------------------------------------------
unsigned char __vectorcall COBasisServer::DatenSatzLoschen(COProtokoll* pRePagServer)
{
  STDSLoschen stDSLoschen; BYTE ucSpalte;
  pRePagServer->Lese(&stDSLoschen.ucBackup, BY_BYTE);
  pRePagServer->Lese(&stDSLoschen.ucTabelle, BY_BYTE);
  stDSLoschen.ulBytes = 2; stDSLoschen.vpstDBRollbackFelder = nullptr; stDSLoschen.pvDatenSatz = stDSLoschen.pvVorherigerDS = nullptr;
  stDSLoschen.vpstFelder = (STFeld*)VMBlock(BY_STFeld * vstTabellen[stDSLoschen.ucTabelle].ucSpalten);
  for(ucSpalte = 0; ucSpalte < vstTabellen[stDSLoschen.ucTabelle].ucSpalten; ucSpalte++)
    ErstelleDatenFelder(vstTabellen[stDSLoschen.ucTabelle].vucStatusSpalten[ucSpalte], stDSLoschen.vpstFelder[ucSpalte].ulLange, stDSLoschen.vpstFelder[ucSpalte].vbWert);

  for(ucSpalte = 0; ucSpalte < vstTabellen[stDSLoschen.ucTabelle].ucSpalten; ucSpalte++){
    switch(FeldTyp(vstTabellen[stDSLoschen.ucTabelle].vucStatusSpalten[ucSpalte])){
      case FT_SHORTSTR:
				pRePagServer->Lese(&stDSLoschen.vpstFelder[ucSpalte].ulLange, BY_BYTE); stDSLoschen.ulBytes++;
        stDSLoschen.vpstFelder[ucSpalte].vbWert = VMBlock(stDSLoschen.vpstFelder[ucSpalte].ulLange);
        pRePagServer->Lese(stDSLoschen.vpstFelder[ucSpalte].vbWert, stDSLoschen.vpstFelder[ucSpalte].ulLange);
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
				pRePagServer->Lese(stDSLoschen.vpstFelder[ucSpalte].vbWert, stDSLoschen.vpstFelder[ucSpalte].ulLange);
        stDSLoschen.ulBytes += stDSLoschen.vpstFelder[ucSpalte].ulLange;
    }
  }

  EnterCriticalSection(&vstTabellen[stDSLoschen.ucTabelle].csTabelle);
  if(TabelleAndern(stDSLoschen, pRePagServer->ucInfo)) FehlerEintrag(pBasisServer->asName, "DBEngine_DatenSatzLoschen", pRePagServer->ucInfo);

  AnderungFreigeben(stDSLoschen); return pRePagServer->ucInfo;
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::FelderErstellen(STDSLoschen& stDSLoschen)
{
  stDSLoschen.ulBytes = 2; stDSLoschen.ucBackup = 0; stDSLoschen.vpstDBRollbackFelder = nullptr; stDSLoschen.pvDatenSatz = stDSLoschen.pvVorherigerDS = nullptr;
  stDSLoschen.vpstFelder = (STFeld*)VMBlock(BY_STFeld * vstTabellen[stDSLoschen.ucTabelle].ucSpalten);
  for(BYTE ucSpalte = 0; ucSpalte < vstTabellen[stDSLoschen.ucTabelle].ucSpalten; ucSpalte++)
    ErstelleDatenFelder(vstTabellen[stDSLoschen.ucTabelle].vucStatusSpalten[ucSpalte], stDSLoschen.vpstFelder[ucSpalte].ulLange, stDSLoschen.vpstFelder[ucSpalte].vbWert);
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::FelderLoschen(STDSLoschen& stDSLoschen)
{
  BYTE ucSpalte;
  if(stDSLoschen.vpstFelder){
    for(ucSpalte = 0; ucSpalte < vstTabellen[stDSLoschen.ucTabelle].ucSpalten; ucSpalte++){
      if(stDSLoschen.vpstFelder[ucSpalte].vbWert) VMFrei(stDSLoschen.vpstFelder[ucSpalte].vbWert);
    }
    VMFrei(stDSLoschen.vpstFelder);
  }
  if(stDSLoschen.vpstDBRollbackFelder){
    for(ucSpalte = 0; ucSpalte < vstTabellen[stDSLoschen.ucTabelle].ucSpalten; ucSpalte++){
      if(stDSLoschen.vpstDBRollbackFelder[ucSpalte].stFeld.vbWert) VMFreiS(vmServer, stDSLoschen.vpstDBRollbackFelder[ucSpalte].stFeld.vbWert);
    }
    VMFreiS(vmServer, stDSLoschen.vpstDBRollbackFelder);
  }
}
//------------------------------------------------------------------------------------------------------------------------------------------
unsigned char __vectorcall COBasisServer::TabelleAndern(_In_ STDSLoschen& stDSLoschen, _Inout_ BYTE& ucInfo)
{
  if(stDSLoschen.pvDatenSatz){ if(DSAlteFeldWerte(stDSLoschen, ucInfo)) return ucInfo; }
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

  if(stDSLoschen.pvDatenSatz){
    if(DatenSatzSchreiben(stDSLoschen, ucInfo)) return ucInfo;
#ifndef HCORE
    if(BDoppel && !stDSLoschen.ucBackup) DatensatzBackup(stDSLoschen, ucInfo);
#endif
    return ucInfo;
  }
  else{
    char cVergleich; BYTE ucSpalte;
    stDSLoschen.pvDatenSatz = vstTabellen[stDSLoschen.ucTabelle].vlTabelle->IteratorToBegin();
    while(stDSLoschen.pvDatenSatz){
			for(ucSpalte = 0; ucSpalte <= vstTabellen[stDSLoschen.ucTabelle].ucLetztesSortierFeld; ucSpalte++){
        cVergleich = FeldVergleich(vstTabellen[stDSLoschen.ucTabelle].vucStatusSpalten[ucSpalte], _Datenfeld_Loschen, stDSLoschen.vpstFelder[ucSpalte]);
        if(cVergleich < 0) break;
        if(cVergleich > 0){ ucInfo = DB_GEANDERTEDATEN; return ucInfo; }

        if(ucSpalte == vstTabellen[stDSLoschen.ucTabelle].ucLetztesSortierFeld){
          if(++ucSpalte == vstTabellen[stDSLoschen.ucTabelle].ucSpalten){
            if(DatenSatzSchreiben(stDSLoschen, ucInfo)) return ucInfo;
#ifndef HCORE
            if(BDoppel && !stDSLoschen.ucBackup) DatensatzBackup(stDSLoschen, ucInfo);
#endif
            return ucInfo;
          }
          for(; ucSpalte < vstTabellen[stDSLoschen.ucTabelle].ucSpalten; ucSpalte++){
            switch(FeldTyp(vstTabellen[stDSLoschen.ucTabelle].vucStatusSpalten[ucSpalte])){
              case FT_VIDEO:
              case FT_AUDIO:
              case FT_DOCUMENT:
              case FT_BIGIMAGE:
              case FT_LONGSTR:
              case FT_MEMOSTR:
              case FT_SMALLIMAGE: cVergleich = 0; break;
              default: if(!_Datenfeld_Loschen.vbWert){
											   LeseFeldS(stDSLoschen.ucTabelle, stDSLoschen.pvDatenSatz, ucSpalte, ucInfo);
												 _Datensatz_Loschen->vstDBFelder[ucSpalte].ucTTL = DB_STDTTL;
											 }
											 cVergleich = FeldVergleich(vstTabellen[stDSLoschen.ucTabelle].vucStatusSpalten[ucSpalte], _Datenfeld_Loschen, stDSLoschen.vpstFelder[ucSpalte]);
            }
            if(!cVergleich){
              if(ucSpalte == vstTabellen[stDSLoschen.ucTabelle].ucSpalten - 1){
                if(DatenSatzSchreiben(stDSLoschen, ucInfo)) return ucInfo;
#ifndef HCORE
                if(BDoppel && !stDSLoschen.ucBackup) DatensatzBackup(stDSLoschen, ucInfo);
#endif
                return ucInfo;
              }
            }
            else break;
          }
        }
      }
      vstTabellen[stDSLoschen.ucTabelle].vlTabelle->NextElement(stDSLoschen.pvDatenSatz, stDSLoschen.pvVorherigerDS);
    }
    ucInfo = DB_GEANDERTEDATEN; return ucInfo;
  }
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::PositionAndern(unsigned char& ucTabelle, unsigned long ulDSNummer, long& lDifferenz, char* pcBuffer, bool bRollback)
{
  void* pvDatenSatz = vstTabellen[ucTabelle].vlTabelle->IteratorToBegin();
  if(pcBuffer){
    long lBufferPointer = 0; USHORT usDSIndexBytes = vstTabellen[ucTabelle].ucSpalten * 4;
    if(bRollback){
      while(pvDatenSatz){
        if(((STDBSatz*)vstTabellen[ucTabelle].vlTabelle->Element(pvDatenSatz))->ulNummer >= ulDSNummer){
          lBufferPointer = usDSIndexBytes + ((((STDBSatz*)vstTabellen[ucTabelle].vlTabelle->Element(pvDatenSatz))->ulNummer - ulDSNummer) * usDSIndexBytes);
          for(BYTE ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++){
            ((STDBSatz*)vstTabellen[ucTabelle].vlTabelle->Element(pvDatenSatz))->vstDBFelder[ucSpalte].lPosition += lDifferenz;
            MemCopy(&pcBuffer[lBufferPointer], &((STDBSatz*)vstTabellen[ucTabelle].vlTabelle->Element(pvDatenSatz))->vstDBFelder[ucSpalte].lPosition, 4);
            lBufferPointer += 4;
          }
          ((STDBSatz*)vstTabellen[ucTabelle].vlTabelle->Element(pvDatenSatz))->ulNummer++;
          vstTabellen[ucTabelle].vlTabelle->NextElement(pvDatenSatz);
        }
        else vstTabellen[ucTabelle].vlTabelle->NextElement(pvDatenSatz);
      }
      vplLetztePositionTab[ucTabelle] += lDifferenz;
      MemCopy(&pcBuffer[usDSIndexBytes + ((vstTabellen[ucTabelle].vlTabelle->Number() - ulDSNummer) * usDSIndexBytes)], &vplLetztePositionTab[ucTabelle], 4);
    }
    else{
      while(pvDatenSatz){
        if(((STDBSatz*)vstTabellen[ucTabelle].vlTabelle->Element(pvDatenSatz))->ulNummer > ulDSNummer){
          lBufferPointer = ((((STDBSatz*)vstTabellen[ucTabelle].vlTabelle->Element(pvDatenSatz))->ulNummer - ulDSNummer - 1) * usDSIndexBytes);
          for(BYTE ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++){
            ((STDBSatz*)vstTabellen[ucTabelle].vlTabelle->Element(pvDatenSatz))->vstDBFelder[ucSpalte].lPosition += lDifferenz;
            MemCopy(&pcBuffer[lBufferPointer], &((STDBSatz*)vstTabellen[ucTabelle].vlTabelle->Element(pvDatenSatz))->vstDBFelder[ucSpalte].lPosition, 4);
            lBufferPointer += 4;
          }
          ((STDBSatz*)vstTabellen[ucTabelle].vlTabelle->Element(pvDatenSatz))->ulNummer--;
          vstTabellen[ucTabelle].vlTabelle->NextElement(pvDatenSatz);
        }
        else vstTabellen[ucTabelle].vlTabelle->NextElement(pvDatenSatz);
      }
      vplLetztePositionTab[ucTabelle] += lDifferenz;
      MemCopy(&pcBuffer[((vstTabellen[ucTabelle].vlTabelle->Number() - ulDSNummer) * usDSIndexBytes)], &vplLetztePositionTab[ucTabelle], 4);
    }
  }
  else{
    while(pvDatenSatz){
      if(((STDBSatz*)vstTabellen[ucTabelle].vlTabelle->Element(pvDatenSatz))->ulNummer >= ulDSNummer){
        for(BYTE ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++)
          ((STDBSatz*)vstTabellen[ucTabelle].vlTabelle->Element(pvDatenSatz))->vstDBFelder[ucSpalte].lPosition += lDifferenz;
        ((STDBSatz*)vstTabellen[ucTabelle].vlTabelle->Element(pvDatenSatz))->ulNummer++;
        vstTabellen[ucTabelle].vlTabelle->NextElement(pvDatenSatz);
      }
      else vstTabellen[ucTabelle].vlTabelle->NextElement(pvDatenSatz);
    }
  }
}
//------------------------------------------------------------------------------------------------------------------------------------------
unsigned char __vectorcall COBasisServer::DatenSatzSchreiben(STDSLoschen& stDSLoschen, _Inout_ BYTE& ucInfo)
{
  HANDLE hDatei = nullptr; ULONG ulBytes; VMBLOCK vbExterneDatei; char cVersuche; LARGE_INTEGER liBytes_Datei; long lDifferenz = 0;
  long lAnfang = ((STDBSatz*)vstTabellen[stDSLoschen.ucTabelle].vlTabelle->Element(stDSLoschen.pvDatenSatz))->vstDBFelder[0].lPosition;
  stDSLoschen.vpstDBRollbackFelder = (STDBFeld*)VMBlockS(vmServer, BY_STDBFeld * vstTabellen[stDSLoschen.ucTabelle].ucSpalten);

  for(BYTE ucSpalte = 0; ucSpalte < vstTabellen[stDSLoschen.ucTabelle].ucSpalten; ucSpalte++){
    stDSLoschen.vpstDBRollbackFelder[ucSpalte].lPosition = _Datensatz_Loschen->vstDBFelder[ucSpalte].lPosition;
    stDSLoschen.vpstDBRollbackFelder[ucSpalte].ucTTL = _Datensatz_Loschen->vstDBFelder[ucSpalte].ucTTL;
    stDSLoschen.vpstDBRollbackFelder[ucSpalte].stFeld.ulLange = _Datenfeld_Loschen.ulLange;
    if(!_Datenfeld_Loschen.ulLange) stDSLoschen.vpstDBRollbackFelder[ucSpalte].stFeld.vbWert = nullptr;
    else{
      switch(FeldTyp(vstTabellen[stDSLoschen.ucTabelle].vucStatusSpalten[ucSpalte])){
        case FT_SMALLIMAGE:
					if(!_Datenfeld_Loschen.vbWert){
						if(LeseFeldDateiS(stDSLoschen.ucTabelle, stDSLoschen.pvDatenSatz, ucSpalte, ucInfo)) break;
					}
          stDSLoschen.vpstDBRollbackFelder[ucSpalte].stFeld.vbWert = VMBlockS(vmServer, _Datenfeld_Loschen.ulLange
                                                                              + *(PUSHORT)_Datenfeld_Loschen.vbWert);
          MemCopy(stDSLoschen.vpstDBRollbackFelder[ucSpalte].stFeld.vbWert, _Datenfeld_Loschen.vbWert, _Datenfeld_Loschen.ulLange
                  + *(PUSHORT)_Datenfeld_Loschen.vbWert);
          ulBytes = vasExternDateipfad->Length() + *(PBYTE)&_Datenfeld_Loschen.vbWert[2] + 22;
          vbExterneDatei = VMBlock(ulBytes--); vbExterneDatei[ulBytes] = 0;
          MemCopy(vbExterneDatei, vasExternDateipfad->c_Str(), vasExternDateipfad->Length());
          MemCopy(&vbExterneDatei[vasExternDateipfad->Length()], &_Datenfeld_Loschen.vbWert[3], *(PBYTE)&_Datenfeld_Loschen.vbWert[2] + 21);

          cVersuche = 4;
          do{
            if(!DeleteFile(vbExterneDatei)){
              ucInfo = DB_DATEIFEHLER;
              if(--cVersuche == 0){
                COStringA asEintrag(cDBEngine); asEintrag += "DatenSatzSchreibenLoschen /Fehlerstelle: 1 - ";
                asEintrag += cKeinLoschzugriff; asEintrag += vbExterneDatei; asEintrag += " - Manuelles löschen notwendig";
                FehlerEintrag(pBasisServer->asName, asEintrag.c_Str(), ucInfo); ucInfo = 0;
              }
              Sleep(1000);
            }
            else ucInfo = DB_KEINFEHLER;
          }
          while(ucInfo);
          VMFreiS(vbExterneDatei); break;
        case FT_VIDEO:
        case FT_AUDIO:
        case FT_DOCUMENT:
        case FT_BIGIMAGE:
        case FT_LONGSTR:
					if(!_Datenfeld_Loschen.vbWert){
						if(LeseFeldDateiS(stDSLoschen.ucTabelle, stDSLoschen.pvDatenSatz, ucSpalte, ucInfo)) break;
					}
          stDSLoschen.vpstDBRollbackFelder[ucSpalte].stFeld.vbWert = VMBlockS(vmServer, _Datenfeld_Loschen.ulLange
                                                                              + *(PUSHORT)_Datenfeld_Loschen.vbWert);
          MemCopy(stDSLoschen.vpstDBRollbackFelder[ucSpalte].stFeld.vbWert, _Datenfeld_Loschen.vbWert, _Datenfeld_Loschen.ulLange
                  + *(PUSHORT)_Datenfeld_Loschen.vbWert);
          ulBytes = vasExternDateipfad->Length() + *(PBYTE)&_Datenfeld_Loschen.vbWert[4] + 22;
          vbExterneDatei = VMBlock(ulBytes--); vbExterneDatei[ulBytes] = 0;
          MemCopy(vbExterneDatei, vasExternDateipfad->c_Str(), vasExternDateipfad->Length());
          MemCopy(&vbExterneDatei[vasExternDateipfad->Length()], &_Datenfeld_Loschen.vbWert[5], *(PBYTE)&_Datenfeld_Loschen.vbWert[4] + 21);

          cVersuche = 4;
          do{
            if(!DeleteFile(vbExterneDatei)){
              ucInfo = DB_DATEIFEHLER;
              if(--cVersuche == 0){
                COStringA asEintrag(cDBEngine); asEintrag += "DatenSatzSchreibenLoschen /Fehlerstelle: 2 - ";
                asEintrag += cKeinLoschzugriff; asEintrag += vbExterneDatei; asEintrag += " - Manuelles löschen notwendig";
                FehlerEintrag(pBasisServer->asName, asEintrag.c_Str(), ucInfo); ucInfo = 0;
              }
              Sleep(1000);
            }
            else ucInfo = DB_KEINFEHLER;
          }
          while(ucInfo);
          VMFreiS(vbExterneDatei); break;
        default:
					if(!_Datenfeld_Loschen.vbWert){
						if(LeseFeldS(stDSLoschen.ucTabelle, stDSLoschen.pvDatenSatz, ucSpalte, ucInfo)) break;
					}
          stDSLoschen.vpstDBRollbackFelder[ucSpalte].stFeld.vbWert = VMBlockS(vmServer, _Datenfeld_Loschen.ulLange);
          MemCopy(stDSLoschen.vpstDBRollbackFelder[ucSpalte].stFeld.vbWert, _Datenfeld_Loschen.vbWert, _Datenfeld_Loschen.ulLange);
      }

      if(ucInfo){ FehlerEintrag(pBasisServer->asName, "DatenSatzSchreibenLoschen /Fehlerstelle: 3", ucInfo); return ucInfo; }
      lDifferenz -= stDSLoschen.vpstDBRollbackFelder[ucSpalte].stFeld.ulLange;
      VMFreiS(vmDBFelder, _Datenfeld_Loschen.vbWert);
    }
  }
  VMFreiS(vmDBFelder, _Datensatz_Loschen->vstDBFelder); DeleteCriticalSection(&_Datensatz_Loschen->csDatensatz);

  long lIndexPosition = ((vstTabellen[stDSLoschen.ucTabelle].vlTabelle->Number() - _Datensatz_Loschen->ulNummer) *
                         vstTabellen[stDSLoschen.ucTabelle].ucSpalten * 4) + 4;
  VMBLOCK vbBuffer = VMBlock(lIndexPosition);
  PositionAndern(stDSLoschen.ucTabelle, _Datensatz_Loschen->ulNummer, lDifferenz, vbBuffer, false);

  VMBLOCK vbBufferDatei; cVersuche = 4;
  do{
    vbBufferDatei = NULL; ucInfo = DB_KEINFEHLER;
    if(INVALID_HANDLE_VALUE != (hDatei = CreateFile(vstTabellen[stDSLoschen.ucTabelle].vbDateiName_dbi, GENERIC_READ, 0, NULL, OPEN_EXISTING,
                                                    FILE_FLAG_OVERLAPPED | FILE_ATTRIBUTE_ARCHIVE, NULL))){
      if(GetFileSizeEx(hDatei, &liBytes_Datei)){
        if(vstTabellen[stDSLoschen.ucTabelle].ucAttribute & AT_CRYPT){
          VMBLOCK vbDatei_dbi = VMBlock(liBytes_Datei.LowPart);
          if(!LeseDatei(hDatei, vbDatei_dbi, liBytes_Datei.LowPart, 0, ucInfo)){

            VMBLOCK vbDatei_Crypt = nullptr;
            if(!DeCryptDatei(vbDatei_dbi, vbDatei_Crypt, liBytes_Datei)){
              VMFrei(vbDatei_dbi); if(vbDatei_Crypt) VMFrei(vbDatei_Crypt); ucInfo = DB_CRYPTFEHLER;
            }
            else{
              VMFrei(vbDatei_dbi);

              liBytes_Datei.LowPart -= vstTabellen[stDSLoschen.ucTabelle].ucSpalten * 4;
              vbBufferDatei = VMBlock(liBytes_Datei.LowPart);
              MemCopy(vbBufferDatei, vbDatei_Crypt, liBytes_Datei.LowPart);
              MemCopy(&vbBufferDatei[liBytes_Datei.LowPart - lIndexPosition], vbBuffer, lIndexPosition);

							VMFrei(vbBuffer); VMFrei(vbDatei_Crypt); vbDatei_Crypt = nullptr;
              if(!EnCryptDatei(vbBufferDatei, vbDatei_Crypt, liBytes_Datei)){
								VMFrei(vbBufferDatei); if(vbDatei_Crypt) VMFrei(vbDatei_Crypt); ucInfo = DB_CRYPTFEHLER;
              }
              else{
                CloseHandle(hDatei); hDatei = nullptr; VMFrei(vbBufferDatei);
                if(INVALID_HANDLE_VALUE != (hDatei = CreateFile(vstTabellen[stDSLoschen.ucTabelle].vbDateiName_dbi, GENERIC_WRITE, 0, NULL, TRUNCATE_EXISTING,
                                                                FILE_FLAG_OVERLAPPED | FILE_ATTRIBUTE_ARCHIVE | FILE_FLAG_WRITE_THROUGH, NULL))){
                  if(SchreibeDatei(hDatei, vbDatei_Crypt, liBytes_Datei.LowPart, 0, ucInfo)) ucInfo = DB_DATEIFEHLER;
                  CloseHandle(hDatei); hDatei = nullptr;
                }
                else ucInfo = DB_DATEIFEHLER;
                VMFrei(vbDatei_Crypt);
              }
            }
          }
        }
        else{
          ulBytes = liBytes_Datei.LowPart - vstTabellen[stDSLoschen.ucTabelle].ucSpalten * 4;
          vbBufferDatei = VMBlock(ulBytes);

          if(!LeseDatei(hDatei, vbBufferDatei, ulBytes, 0, ucInfo)){
            MemCopy(&vbBufferDatei[ulBytes - lIndexPosition], vbBuffer, lIndexPosition);

						VMFrei(vbBuffer); CloseHandle(hDatei); hDatei = nullptr;
            if(INVALID_HANDLE_VALUE != (hDatei = CreateFile(vstTabellen[stDSLoschen.ucTabelle].vbDateiName_dbi, GENERIC_WRITE, 0, NULL, TRUNCATE_EXISTING,
                                                            FILE_FLAG_OVERLAPPED | FILE_ATTRIBUTE_ARCHIVE | FILE_FLAG_WRITE_THROUGH, NULL))){
              if(SchreibeDatei(hDatei, vbBufferDatei, ulBytes, 0, ucInfo)) ucInfo = DB_DATEIFEHLER;
              CloseHandle(hDatei); hDatei = nullptr;
            }
            else ucInfo = DB_DATEIFEHLER;
          }
        }
        VMFrei(vbBufferDatei);
      }
      else ucInfo = DB_DATEIFEHLER;
    }
    else ucInfo = DB_DATEIFEHLER;

    if(ucInfo){
      if(hDatei) CloseHandle(hDatei);
      if(vbBufferDatei){ VMFrei(vbBufferDatei); vbBufferDatei = nullptr; }
      if(--cVersuche == 0){
        BYTE ucFehlercode = ucInfo;
        VMFrei(vbBuffer); vbBuffer = nullptr; DatenSatzRollback(stDSLoschen, lDifferenz, vbBuffer, ucInfo);
        COStringA asEintrag(cDBEngine); asEintrag += "DatenSatzSchreibenLoschen /Fehlerstelle: 4 - "; asEintrag += cKeinSchreibzugriff;
        asEintrag += vstTabellen[stDSLoschen.ucTabelle].vbDateiName_dbi; FehlerEintrag(pBasisServer->asName, asEintrag.c_Str(), ucInfo);
        ucInfo = ucFehlercode; return ucInfo;
      }
      Sleep(1000);
    }
  }
  while(ucInfo);

  cVersuche = 4;
  do{
    vbBuffer = nullptr; ucInfo = DB_KEINFEHLER;
    if(INVALID_HANDLE_VALUE != (hDatei = CreateFile(vstTabellen[stDSLoschen.ucTabelle].vbDateiName_dbd, GENERIC_READ, 0, NULL, OPEN_EXISTING,
                                                    FILE_FLAG_OVERLAPPED | FILE_ATTRIBUTE_ARCHIVE, NULL))){
      if(GetFileSizeEx(hDatei, &liBytes_Datei)){
        if(vstTabellen[stDSLoschen.ucTabelle].ucAttribute & AT_CRYPT){
          VMBLOCK vbDatei_dbd = VMBlock(liBytes_Datei.LowPart);
          if(!LeseDatei(hDatei, vbDatei_dbd, liBytes_Datei.LowPart, 0, ucInfo)){

            VMBLOCK vbDatei_Crypt = nullptr;
            if(!DeCryptDatei(vbDatei_dbd, vbDatei_Crypt, liBytes_Datei)){
              VMFrei(vbDatei_dbd); if(vbDatei_Crypt) VMFrei(vbDatei_Crypt); ucInfo = DB_CRYPTFEHLER;
            }
            else{
              VMFrei(vbDatei_dbd);
              liBytes_Datei.LowPart += lDifferenz;
              vbBuffer = VMBlock(liBytes_Datei.LowPart);
              MemCopy(vbBuffer, vbDatei_Crypt, liBytes_Datei.LowPart);
              MemCopy(&vbBuffer[lAnfang], &vbDatei_Crypt[lAnfang - lDifferenz], vplLetztePositionTab[stDSLoschen.ucTabelle] - lAnfang);
              VMFrei(vbDatei_Crypt); vbDatei_Crypt = nullptr;
              if(!EnCryptDatei(vbBuffer, vbDatei_Crypt, liBytes_Datei)){
                 if(vbDatei_Crypt) VMFrei(vbDatei_Crypt); ucInfo = DB_CRYPTFEHLER;
              }
              else{
                CloseHandle(hDatei); hDatei = nullptr; VMFrei(vbBuffer);
                if(INVALID_HANDLE_VALUE != (hDatei = CreateFile(vstTabellen[stDSLoschen.ucTabelle].vbDateiName_dbd, GENERIC_WRITE, 0, NULL, TRUNCATE_EXISTING,
                                                                FILE_FLAG_OVERLAPPED | FILE_ATTRIBUTE_ARCHIVE | FILE_FLAG_WRITE_THROUGH, NULL))){
                  if(SchreibeDatei(hDatei, vbDatei_Crypt, liBytes_Datei.LowPart, 0, ucInfo)) ucInfo = DB_DATEIFEHLER;
                  CloseHandle(hDatei); hDatei = nullptr;
                }
                else ucInfo = DB_DATEIFEHLER;
								VMFrei(vbDatei_Crypt);
              }
            }
          }
        }
        else{
          ulBytes = liBytes_Datei.LowPart + lDifferenz;
          vbBuffer = VMBlock(ulBytes);
          if(!LeseDatei(hDatei, vbBuffer, ulBytes, 0, ucInfo)){
            if(!LeseDatei(hDatei, &vbBuffer[lAnfang], vplLetztePositionTab[stDSLoschen.ucTabelle] - lAnfang, lAnfang - lDifferenz, ucInfo)){
              CloseHandle(hDatei); hDatei = NULL;
              if(INVALID_HANDLE_VALUE != (hDatei = CreateFile(vstTabellen[stDSLoschen.ucTabelle].vbDateiName_dbd, GENERIC_WRITE, 0, NULL, TRUNCATE_EXISTING,
                                                              FILE_FLAG_OVERLAPPED | FILE_ATTRIBUTE_ARCHIVE | FILE_FLAG_WRITE_THROUGH, NULL))){
                if(SchreibeDatei(hDatei, vbBuffer, ulBytes, 0, ucInfo)) ucInfo = DB_DATEIFEHLER;
                CloseHandle(hDatei); hDatei = nullptr; VMFrei(vbBuffer); vbBuffer = nullptr;
              }
              else{ VMFrei(vbBuffer); ucInfo = DB_DATEIFEHLER; }
            }
            else{ VMFrei(vbBuffer); ucInfo = DB_DATEIFEHLER; }
          }
          else{ VMFrei(vbBuffer); ucInfo = DB_DATEIFEHLER; }
        }
      }
      else ucInfo = DB_DATEIFEHLER;
    }
    else ucInfo = DB_DATEIFEHLER;

    if(ucInfo){
      if(hDatei) CloseHandle(hDatei); if(vbBuffer){ VMFrei(vbBuffer); vbBuffer = nullptr; }
      if(--cVersuche == 0){
        BYTE ucFehlercode = ucInfo;
        COStringA asEintrag(cDBEngine); asEintrag += "DatenSatzSchreibenLoschen /Fehlerstelle: 5 - "; asEintrag += cKeinSchreibzugriff;
        asEintrag += vstTabellen[stDSLoschen.ucTabelle].vbDateiName_dbd; FehlerEintrag(pBasisServer->asName, asEintrag.c_Str(), ucInfo);
        vbBuffer = VMBlock(lIndexPosition + vstTabellen[stDSLoschen.ucTabelle].ucSpalten * 4);
        if(INVALID_HANDLE_VALUE != (hDatei = CreateFile(vstTabellen[stDSLoschen.ucTabelle].vbDateiName_dbi, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING,
                                                        FILE_FLAG_OVERLAPPED | FILE_ATTRIBUTE_ARCHIVE | FILE_FLAG_WRITE_THROUGH, NULL))){
          if(GetFileSizeEx(hDatei, &liBytes_Datei)){
            if(vstTabellen[stDSLoschen.ucTabelle].ucAttribute & AT_CRYPT){
              VMBLOCK vbDatei_dbi = VMBlock(liBytes_Datei.LowPart);
              if(!LeseDatei(hDatei, vbDatei_dbi, liBytes_Datei.LowPart, 0, ucInfo)){

                VMBLOCK vbDatei_Crypt = nullptr;
                if(!DeCryptDatei(vbDatei_dbi, vbDatei_Crypt, liBytes_Datei)){
                  VMFrei(vbDatei_dbi); if(vbDatei_Crypt) VMFrei(vbDatei_Crypt); ucInfo = DB_CRYPTFEHLER;
                }
                else{
                  MemCopy(&vbDatei_Crypt[liBytes_Datei.LowPart - lIndexPosition], vbBuffer, lIndexPosition + vstTabellen[stDSLoschen.ucTabelle].ucSpalten * 4);
                  VMFrei(vbDatei_Crypt); vbDatei_Crypt = nullptr;
                  if(EnCryptDatei(vbDatei_Crypt, vbDatei_dbi, liBytes_Datei)){
                    VMFrei(vbDatei_dbi); if(vbDatei_Crypt) VMFrei(vbDatei_Crypt); ucInfo = DB_CRYPTFEHLER;
                  }
                  else{
                    SchreibeDatei(hDatei, vbDatei_dbi, liBytes_Datei.LowPart, 0, ucInfo);
                    VMFrei(vbDatei_dbi);
                  }
                }
              }
            }
            else SchreibeDatei(hDatei, vbBuffer, lIndexPosition + vstTabellen[stDSLoschen.ucTabelle].ucSpalten * 4, liBytes_Datei.LowPart - lIndexPosition, ucInfo);
          }
          else ucInfo = DB_DATEIFEHLER;
          CloseHandle(hDatei); hDatei = nullptr;
        }
        else ucInfo = DB_DATEIFEHLER;

        if(ucInfo){
          COStringA asEintrag(cDBEngine); asEintrag += "DatenSatzSchreibenLoschen /Fehlerstelle: 6 - Datei: ";
          asEintrag += vstTabellen[stDSLoschen.ucTabelle].vbDateiName_dbi; asEintrag += " NICHT erfolgreich zurück gesetzt"; FehlerEintrag(pBasisServer->asName, asEintrag.c_Str(), ucInfo);
          return ucInfo;
        }
        asEintrag = cDBEngine; asEintrag += "DatenSatzSchreibenLoschen /Fehlerstelle: 7 - Datei: ";
        asEintrag += vstTabellen[stDSLoschen.ucTabelle].vbDateiName_dbi; asEintrag += " erfolgreich zurück gesetzt"; FehlerEintrag(pBasisServer->asName, asEintrag.c_Str(), ucInfo);
        ucInfo = ucFehlercode; return ucInfo;
      }
      Sleep(1000);
    }
  }
  while(ucInfo);

  vstTabellen[stDSLoschen.ucTabelle].vlTabelle->DeleteElement(stDSLoschen.pvDatenSatz, stDSLoschen.pvVorherigerDS, true);

  if(vstTabellen[stDSLoschen.ucTabelle].ucWurzeln){
    if(vstTabellen[stDSLoschen.ucTabelle].vlTabelle->Number() > 3){
      void* pvDatensatz; BYTE ucWurzel = 0, ucBSTSpalte = BSTSpalte(stDSLoschen.ucTabelle, ucWurzel);
      if(!ucWurzel && !ucBSTSpalte){
        if(stDSLoschen.vbWurzeln[ucWurzel]){
          if(!stDSLoschen.pvVorherigerDS || FeldVergleich(vstTabellen[stDSLoschen.ucTabelle].vucStatusSpalten[ucBSTSpalte],
            ((STDBSatz*)vstTabellen[stDSLoschen.ucTabelle].vlTabelle->Element(stDSLoschen.pvVorherigerDS))->vstDBFelder[ucBSTSpalte].stFeld, stDSLoschen.vpstFelder[ucBSTSpalte])){
            pvDatensatz = stDSLoschen.pvVorherigerDS;
            if(pvDatensatz) vstTabellen[stDSLoschen.ucTabelle].vlTabelle->NextElement(pvDatensatz);
            if(!pvDatensatz || FeldVergleich(vstTabellen[stDSLoschen.ucTabelle].vucStatusSpalten[ucBSTSpalte],
              ((STDBSatz*)vstTabellen[stDSLoschen.ucTabelle].vlTabelle->Element(pvDatensatz))->vstDBFelder[ucBSTSpalte].stFeld, stDSLoschen.vpstFelder[ucBSTSpalte])){
              BSTLoschen(stDSLoschen.ucTabelle, ucWurzel, stDSLoschen.vpstVorherigerKt[ucWurzel], stDSLoschen.vcKnoten[ucWurzel]);
            }
            else{
              if(!stDSLoschen.vcKnoten[ucWurzel]) vstTabellen[stDSLoschen.ucTabelle].vpstWurzel[ucWurzel]->pvDatenSatz = pvDatensatz;
              else if(stDSLoschen.vcKnoten[ucWurzel] < 0) stDSLoschen.vpstVorherigerKt[ucWurzel]->pstLinks->pvDatenSatz = pvDatensatz;
              else stDSLoschen.vpstVorherigerKt[ucWurzel]->pstRechts->pvDatenSatz = pvDatensatz;
            }
          }
        }
        ucWurzel++;
      }
      while(ucWurzel < vstTabellen[stDSLoschen.ucTabelle].ucWurzeln){
        if(stDSLoschen.vbWurzeln[ucWurzel]) BSTLoschen(stDSLoschen.ucTabelle, ucWurzel, stDSLoschen.vpstVorherigerKt[ucWurzel], stDSLoschen.vcKnoten[ucWurzel]);
        ucWurzel++;
      }
    }
    else{
      for(BYTE ucWurzel = 0; ucWurzel < vstTabellen[stDSLoschen.ucTabelle].ucWurzeln; ucWurzel++){
        if(vstTabellen[stDSLoschen.ucTabelle].vpstWurzel[ucWurzel]){
          BSTEntfernen(stDSLoschen.ucTabelle, vstTabellen[stDSLoschen.ucTabelle].vpstWurzel[ucWurzel]);
          vstTabellen[stDSLoschen.ucTabelle].vpstWurzel[ucWurzel] = nullptr;
        }
      }
    }
    VMFrei(stDSLoschen.vbWurzeln); VMFrei(stDSLoschen.vcKnoten); VMFrei(stDSLoschen.vpstVorherigerKt);
  }
  return ucInfo;
}
//------------------------------------------------------------------------------------------------------------------------------------------
#ifndef HCORE
void __vectorcall COBasisServer::DatensatzBackup(_In_ STDSLoschen& stDSLoschen, _Inout_ BYTE& ucInfo)
{
  BYTE ucByte = CS_DBDATENSATZLOSCHEN;
  VMBLOCK vbDSLoschen = VMBlockS(vmServer, stDSLoschen.ulBytes + 5);
  stDSLoschen.ucBackup = 1;
  MemCopy(vbDSLoschen, &stDSLoschen.ulBytes, BY_ULONG); stDSLoschen.ulBytes = BY_ULONG;
  MemCopy(&vbDSLoschen[stDSLoschen.ulBytes], &ucByte, BY_BYTE); stDSLoschen.ulBytes++;
  MemCopy(&vbDSLoschen[stDSLoschen.ulBytes], &stDSLoschen.ucBackup, BY_BYTE); stDSLoschen.ulBytes++;
  MemCopy(&vbDSLoschen[stDSLoschen.ulBytes], &stDSLoschen.ucTabelle, BY_BYTE); stDSLoschen.ulBytes++;
  for(BYTE ucSpalte = 0; ucSpalte < vstTabellen[stDSLoschen.ucTabelle].ucSpalten; ucSpalte++){
    switch(FeldTyp(vstTabellen[stDSLoschen.ucTabelle].vucStatusSpalten[ucSpalte])){
      case FT_SHORTSTR:	  ucByte = (BYTE)stDSLoschen.vpstFelder[ucSpalte].ulLange; MemCopy(&vbDSLoschen[stDSLoschen.ulBytes], &ucByte, BY_BYTE); stDSLoschen.ulBytes++;
                          MemCopy(&vbDSLoschen[stDSLoschen.ulBytes], stDSLoschen.vpstFelder[ucSpalte].vbWert, stDSLoschen.vpstFelder[ucSpalte].ulLange);
                          stDSLoschen.ulBytes += stDSLoschen.vpstFelder[ucSpalte].ulLange;
                          break;
      case FT_VIDEO:
      case FT_AUDIO:
      case FT_DOCUMENT:
      case FT_BIGIMAGE:
      case FT_LONGSTR:
      case FT_MEMOSTR:
      case FT_SMALLIMAGE: break;
      default:    			  MemCopy(&vbDSLoschen[stDSLoschen.ulBytes], stDSLoschen.vpstFelder[ucSpalte].vbWert, stDSLoschen.vpstFelder[ucSpalte].ulLange);
                          stDSLoschen.ulBytes += stDSLoschen.vpstFelder[ucSpalte].ulLange;
    }
  }
  if(!AnderungBackup(vbDSLoschen)) AnderungRollback(stDSLoschen, ucInfo);
  else stDSLoschen.ucBackup = 0;
}
#endif
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::DatenSatzRollback(_In_ STDSLoschen& stDSLoschen, _Inout_ long& lDifferenz, _Inout_ char* pcBuffer, _Inout_ BYTE& ucInfo)
{
  long lBufferPointer = 0; VMBLOCK vbExterneDatei; ULONG ulBytes; char cVersuche; HANDLE hDatei;
  _Datensatz_Loschen->vstDBFelder = (STDBFeld*)VMBlockS(vmDBFelder, BY_STDBFeld * vstTabellen[stDSLoschen.ucTabelle].ucSpalten);
  InitializeCriticalSection(&_Datensatz_Loschen->csDatensatz);

  for(BYTE ucSpalte = 0; ucSpalte < vstTabellen[stDSLoschen.ucTabelle].ucSpalten; ucSpalte++){
    _Datensatz_Loschen->vstDBFelder[ucSpalte].ucTTL = stDSLoschen.vpstDBRollbackFelder[ucSpalte].ucTTL;
    _Datensatz_Loschen->vstDBFelder[ucSpalte].lPosition = stDSLoschen.vpstDBRollbackFelder[ucSpalte].lPosition;
    _Datenfeld_Loschen.ulLange = stDSLoschen.vpstDBRollbackFelder[ucSpalte].stFeld.ulLange;

    if(!stDSLoschen.vpstDBRollbackFelder[ucSpalte].stFeld.ulLange) _Datenfeld_Loschen.vbWert = nullptr;
    else{
      switch(FeldTyp(vstTabellen[stDSLoschen.ucTabelle].vucStatusSpalten[ucSpalte])){
        case FT_SMALLIMAGE: 
					ulBytes = stDSLoschen.vpstDBRollbackFelder[ucSpalte].stFeld.ulLange + *(PUSHORT)stDSLoschen.vpstDBRollbackFelder[ucSpalte].stFeld.vbWert;
          _Datenfeld_Loschen.vbWert = VMBlockS(vmDBFelder, ulBytes);
          MemCopy(_Datenfeld_Loschen.vbWert, stDSLoschen.vpstDBRollbackFelder[ucSpalte].stFeld.vbWert, ulBytes);

          ulBytes = vasExternDateipfad->Length() + *(PBYTE)&stDSLoschen.vpstDBRollbackFelder[ucSpalte].stFeld.vbWert[2] + 22;
          vbExterneDatei = VMBlockS(ulBytes--); vbExterneDatei[ulBytes] = 0;
          MemCopy(vbExterneDatei, vasExternDateipfad->c_Str(), vasExternDateipfad->Length());
          MemCopy(&vbExterneDatei[vasExternDateipfad->Length()], &stDSLoschen.vpstDBRollbackFelder[ucSpalte].stFeld.vbWert[3],
                  *(PBYTE)&stDSLoschen.vpstDBRollbackFelder[ucSpalte].stFeld.vbWert[2] + 21);

          cVersuche = 4;
          do{
            ucInfo = DB_KEINFEHLER;
            if(INVALID_HANDLE_VALUE != (hDatei = CreateFile(vbExterneDatei, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
                                                            FILE_FLAG_OVERLAPPED | FILE_ATTRIBUTE_ARCHIVE | FILE_FLAG_WRITE_THROUGH, NULL))){
              if(!SchreibeDatei(hDatei, &stDSLoschen.vpstDBRollbackFelder[ucSpalte].stFeld.vbWert[stDSLoschen.vpstDBRollbackFelder[ucSpalte].stFeld.ulLange],
                                *(PUSHORT)stDSLoschen.vpstDBRollbackFelder[ucSpalte].stFeld.vbWert, 0, ucInfo))
                CloseHandle(hDatei);
            }
            else ucInfo = DB_DATEIFEHLER;

            if(ucInfo){
              if(hDatei != INVALID_HANDLE_VALUE) CloseHandle(hDatei);
              if(--cVersuche == 0){
                COStringA asEintrag(cDBEngine); asEintrag += "DatenSatzRollbackLoschen /Fehlerstelle: 1 - Externedatei: ";
                asEintrag += vbExterneDatei; asEintrag += " konnte nicht wiederhergestellt werden"; FehlerEintrag(pBasisServer->asName, asEintrag.c_Str(), ucInfo);
                ucInfo = 0;
              }
              Sleep(1000);
            }
          }
          while(ucInfo);
          VMFreiS(vbExterneDatei); break;
        case FT_VIDEO:
        case FT_AUDIO:
        case FT_DOCUMENT:
        case FT_BIGIMAGE:
        case FT_LONGSTR:
					ulBytes = stDSLoschen.vpstDBRollbackFelder[ucSpalte].stFeld.ulLange + *(PULONG)stDSLoschen.vpstDBRollbackFelder[ucSpalte].stFeld.vbWert;
          _Datenfeld_Loschen.vbWert = VMBlockS(vmDBFelder, ulBytes);
          MemCopy(_Datenfeld_Loschen.vbWert, stDSLoschen.vpstDBRollbackFelder[ucSpalte].stFeld.vbWert, ulBytes);

          ulBytes = vasExternDateipfad->Length() + *(PBYTE)&stDSLoschen.vpstDBRollbackFelder[ucSpalte].stFeld.vbWert[4] + 22;
          vbExterneDatei = VMBlockS(ulBytes--); vbExterneDatei[ulBytes] = 0;
          MemCopy(vbExterneDatei, vasExternDateipfad->c_Str(), vasExternDateipfad->Length());
          MemCopy(&vbExterneDatei[vasExternDateipfad->Length()], &stDSLoschen.vpstDBRollbackFelder[ucSpalte].stFeld.vbWert[5],
                  *(PBYTE)&stDSLoschen.vpstDBRollbackFelder[ucSpalte].stFeld.vbWert[4] + 21);

          cVersuche = 4;
          do{
            ucInfo = DB_KEINFEHLER;
            if(INVALID_HANDLE_VALUE != (hDatei = CreateFile(vbExterneDatei, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
                                                            FILE_FLAG_OVERLAPPED | FILE_ATTRIBUTE_ARCHIVE | FILE_FLAG_WRITE_THROUGH, NULL))){
              if(!SchreibeDatei(hDatei, &stDSLoschen.vpstDBRollbackFelder[ucSpalte].stFeld.vbWert[stDSLoschen.vpstDBRollbackFelder[ucSpalte].stFeld.ulLange],
                                *(PUSHORT)stDSLoschen.vpstDBRollbackFelder[ucSpalte].stFeld.vbWert, 0, ucInfo))
                CloseHandle(hDatei);
            }
            else ucInfo = DB_DATEIFEHLER;

            if(ucInfo){
              if(hDatei != INVALID_HANDLE_VALUE) CloseHandle(hDatei);
              if(--cVersuche == 0){
                COStringA asEintrag(cDBEngine); asEintrag += "DatenSatzRollbackLoschen /Fehlerstelle: 2 - Externedatei: ";
                asEintrag += vbExterneDatei; asEintrag += " konnte nicht wiederhergestellt werden"; FehlerEintrag(pBasisServer->asName, asEintrag.c_Str(), ucInfo);
                ucInfo = 0;
              }
              Sleep(1000);
            }
          }
          while(ucInfo);
          VMFreiS(vbExterneDatei); break;
        default:
					_Datenfeld_Loschen.vbWert = VMBlockS(vmDBFelder, stDSLoschen.vpstDBRollbackFelder[ucSpalte].stFeld.ulLange);
          MemCopy(_Datenfeld_Loschen.vbWert, stDSLoschen.vpstDBRollbackFelder[ucSpalte].stFeld.vbWert, stDSLoschen.vpstDBRollbackFelder[ucSpalte].stFeld.ulLange);
      }
    }
    if(pcBuffer){ MemCopy(&pcBuffer[lBufferPointer], &stDSLoschen.vpstDBRollbackFelder[ucSpalte].lPosition, BY_LONG); lBufferPointer += BY_LONG; }
  }

  lDifferenz *= -1;
  PositionAndern(stDSLoschen.ucTabelle, _Datensatz_Loschen->ulNummer, lDifferenz, pcBuffer, true);
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::AnderungRollback(_In_ STDSLoschen& stDSLoschen, _Inout_ BYTE& ucInfo)
{
  BYTE ucInfo_Rollback = ucInfo; ucInfo = 0;
  STDSEinfugen stDSEinfugen;
  stDSEinfugen.ucTabelle = stDSLoschen.ucTabelle; stDSEinfugen.ucBackup = stDSLoschen.ucBackup;
  stDSEinfugen.ulBytes = 2; stDSEinfugen.bGesperrt = true;
  stDSEinfugen.vpstFelder = (STFeld*)VMBlock(BY_STFeld * vstTabellen[stDSEinfugen.ucTabelle].ucSpalten);
  for(BYTE ucSpalte = 0; ucSpalte < vstTabellen[stDSEinfugen.ucTabelle].ucSpalten; ucSpalte++)
    ErstelleDatenFelder(vstTabellen[stDSEinfugen.ucTabelle].vucStatusSpalten[ucSpalte], stDSEinfugen.vpstFelder[ucSpalte].ulLange, stDSEinfugen.vpstFelder[ucSpalte].vbWert);
  stDSEinfugen.pvVorherigerDS = stDSLoschen.pvVorherigerDS;
  if(stDSEinfugen.pvVorherigerDS){
    vstTabellen[stDSLoschen.ucTabelle].vlTabelle->NextElement(stDSLoschen.pvVorherigerDS);
    stDSEinfugen.pvDatenSatz = stDSLoschen.pvVorherigerDS;
  }
  else stDSEinfugen.pvDatenSatz = vstTabellen[stDSLoschen.ucTabelle].vlTabelle->IteratorToBegin();

  for(BYTE ucSpalte = 0; ucSpalte < vstTabellen[stDSEinfugen.ucTabelle].ucSpalten; ucSpalte++){
    switch(FeldTyp(vstTabellen[stDSEinfugen.ucTabelle].vucStatusSpalten[ucSpalte])){
      case FT_SHORTSTR:
				stDSEinfugen.vpstFelder[ucSpalte].ulLange = stDSLoschen.vpstDBRollbackFelder[ucSpalte].stFeld.ulLange; stDSEinfugen.ulBytes++;
        if(stDSEinfugen.vpstFelder[ucSpalte].ulLange){
          stDSEinfugen.vpstFelder[ucSpalte].vbWert = VMBlock(stDSEinfugen.vpstFelder[ucSpalte].ulLange);
          MemCopy(stDSEinfugen.vpstFelder[ucSpalte].vbWert, stDSLoschen.vpstDBRollbackFelder[ucSpalte].stFeld.vbWert, stDSEinfugen.vpstFelder[ucSpalte].ulLange);
          stDSEinfugen.ulBytes += stDSEinfugen.vpstFelder[ucSpalte].ulLange;
        } break;
      case FT_MEMOSTR: 
				stDSEinfugen.vpstFelder[ucSpalte].ulLange = stDSLoschen.vpstDBRollbackFelder[ucSpalte].stFeld.ulLange; stDSEinfugen.ulBytes += BY_USHORT;
        if(stDSEinfugen.vpstFelder[ucSpalte].ulLange){
          stDSEinfugen.vpstFelder[ucSpalte].vbWert = VMBlock(stDSEinfugen.vpstFelder[ucSpalte].ulLange);
          MemCopy(stDSEinfugen.vpstFelder[ucSpalte].vbWert, stDSLoschen.vpstDBRollbackFelder[ucSpalte].stFeld.vbWert, stDSEinfugen.vpstFelder[ucSpalte].ulLange);
          stDSEinfugen.ulBytes += stDSEinfugen.vpstFelder[ucSpalte].ulLange;
        } break;
      case FT_SMALLIMAGE:
				stDSEinfugen.vpstFelder[ucSpalte].ulLange = stDSLoschen.vpstDBRollbackFelder[ucSpalte].stFeld.ulLange; stDSEinfugen.ulBytes += BY_USHORT;
        if(stDSEinfugen.vpstFelder[ucSpalte].ulLange){
          stDSEinfugen.vpstFelder[ucSpalte].ulLange += *(PUSHORT)stDSLoschen.vpstDBRollbackFelder[ucSpalte].stFeld.vbWert;
          stDSEinfugen.vpstFelder[ucSpalte].vbWert = VMBlock(stDSEinfugen.vpstFelder[ucSpalte].ulLange);
          MemCopy(stDSEinfugen.vpstFelder[ucSpalte].vbWert, stDSLoschen.vpstDBRollbackFelder[ucSpalte].stFeld.vbWert, stDSEinfugen.vpstFelder[ucSpalte].ulLange);
          stDSEinfugen.ulBytes += stDSEinfugen.vpstFelder[ucSpalte].ulLange;
        } break;
      case FT_VIDEO:
      case FT_AUDIO:
      case FT_DOCUMENT:
      case FT_BIGIMAGE:
      case FT_LONGSTR: 
				stDSEinfugen.vpstFelder[ucSpalte].ulLange = stDSLoschen.vpstDBRollbackFelder[ucSpalte].stFeld.ulLange; stDSEinfugen.ulBytes += BY_ULONG;
        if(stDSEinfugen.vpstFelder[ucSpalte].ulLange){
          stDSEinfugen.vpstFelder[ucSpalte].ulLange += *(PULONG)stDSLoschen.vpstDBRollbackFelder[ucSpalte].stFeld.vbWert;
          stDSEinfugen.vpstFelder[ucSpalte].vbWert = VMBlock(stDSEinfugen.vpstFelder[ucSpalte].ulLange);
          MemCopy(stDSEinfugen.vpstFelder[ucSpalte].vbWert, stDSLoschen.vpstDBRollbackFelder[ucSpalte].stFeld.vbWert, stDSEinfugen.vpstFelder[ucSpalte].ulLange);
          stDSEinfugen.ulBytes += stDSEinfugen.vpstFelder[ucSpalte].ulLange;
        } break;
      default:
				MemCopy(stDSEinfugen.vpstFelder[ucSpalte].vbWert, stDSLoschen.vpstDBRollbackFelder[ucSpalte].stFeld.vbWert, stDSEinfugen.vpstFelder[ucSpalte].ulLange);
        stDSEinfugen.ulBytes += stDSEinfugen.vpstFelder[ucSpalte].ulLange;
    }
  }

  DatenSatzSchreiben(stDSEinfugen, ucInfo);
#ifndef HCORE
  if(BDoppel && !stDSEinfugen.ucBackup && !ucInfo) DatensatzBackup(stDSEinfugen, ucInfo);
#endif
  FelderLoschen(stDSEinfugen);
  ucInfo = ucInfo_Rollback;
}
//------------------------------------------------------------------------------------------------------------------------------------------