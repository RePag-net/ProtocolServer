/******************************************************************************
MIT License

Copyright(c) 2025 René Pagel

Filename: OBasisServer.h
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
#pragma once
#include "OProtokollServer.h"
#define DB_STDTTL 2
#define _ulSockaddr ((sockaddr_in*)pRePagServer->vbSockaddr)->sin_addr.s_addr
//-------------------------------------------------------------------------------------------------------------------------------------------
typedef struct STFeld
{
  VMBLOCK vbWert;
  unsigned long ulLange;
} STFeld;
#ifndef _64bit
#define BY_STFeld 8
#else
#define BY_STFeld 16
#endif
//-------------------------------------------------------------------------------------------------------------------------------------------
typedef struct STDBFeld
{
  STFeld stFeld;
  long lPosition;
  BYTE ucTTL;
} STDBFeld;
#ifndef _64bit
#define BY_STDBFeld 16
#else
#define BY_STDBFeld 24
#endif
//-------------------------------------------------------------------------------------------------------------------------------------------
typedef struct STBaumKnoten
{
  STBaumKnoten* pstLinks;
  STBaumKnoten* pstRechts;
  void* pvDatenSatz;
} STBaumKnoten;
#ifndef _64bit
#define BY_STBaumKnoten 12
#else
#define BY_STBaumKnoten 24
#endif
//-------------------------------------------------------------------------------------------------------------------------------------------
struct STDSAndern
{
  STFeld* vpstFelderAlt;
  STFeld* vpstFelder;
  STFeld* vpstRollbackFelder;
  BYTE ucTabelle;
  BYTE ucBackup;
  bool bSortierAnderung;
  unsigned long ulBytes;
  unsigned long ulBytesAlt;
  void* pvDatenSatz;
  void* pvEinfugenDS;
  void* pvLoschenDS;
  STBaumKnoten** vpstVorherigerKt;
  char* vcKnoten;
  bool* vbWurzeln;
};
//------------------------------------------------------------------------------------------------------------------------------------------
struct STDSEinfugen
{
  STFeld* vpstFelder;
  BYTE ucTabelle;
  BYTE ucBackup;
  bool bGesperrt;
  unsigned long ulBytes;
  void* pvDatenSatz;
  void* pvVorherigerDS;
};
//-------------------------------------------------------------------------------------------------------------------------------------------
struct STDSLoschen
{
  STFeld* vpstFelder;
  BYTE ucTabelle;
  BYTE ucBackup;
  unsigned long ulBytes;
  STDBFeld* vpstDBRollbackFelder;
  void* pvDatenSatz;
  void* pvVorherigerDS;
  STBaumKnoten** vpstVorherigerKt;
  char* vcKnoten;
  bool* vbWurzeln;
};
//------------------------------------------------------------------------------------------------------------------------------------------
typedef struct STSocket
{
	unsigned long ulSockaddrIV4_1;
	unsigned long ulSockaddrIV4_2;
	STSockAdresse stSockaddrIV6_1;
	STSockAdresse stSockaddrIV6_2;
  BIT128 bit128Core_1;
  BIT128 bit128Core_2;
} STSocket;
//------------------------------------------------------------------------------------------------------------------------------------------
class COBasisServer
{
	friend void __vectorcall frDBInitalisieren(void);

private:
  struct STDBSatz
  {
    unsigned long ulNummer;
    STDBFeld* vstDBFelder;
    CRITICAL_SECTION csDatensatz;
  };
  struct STTabelle
  {
    BYTE ucAttribute;
    VMBLOCK vbDateiName_dbd;
    VMBLOCK vbDateiName_dbi;
		VMBLOCK vbDateiName_tmd;
		VMBLOCK vbDateiName_tmi;
    COList* vlTabelle;
    STBaumKnoten** vpstWurzel;
    BYTE ucSpalten;
    BYTE ucWurzeln;
    BYTE* vucStatusSpalten;
    BYTE ucLetztesSortierFeld;
    CRITICAL_SECTION csTabelle;
  };
  STTabelle* vstTabellen;
  long* vplLetztePositionTab;
  COStringA* vasExternDateipfad;
  VMBLOCK __vectorcall LeseFeld(_In_ BYTE& ucTabelle, _In_ void* pvDatenSatz, _In_ BYTE& ucSpalte, _Out_ BYTE& ucInfo);
  VMBLOCK __vectorcall LeseFeldS(_In_ BYTE& ucTabelle, _In_ void* pvDatenSatz, _In_ BYTE& ucSpalte, _Out_ BYTE& ucInfo);
  BYTE __vectorcall LeseFeldDatei(_In_ BYTE& ucTabelle, _In_ void* pvDatenSatz, _In_ BYTE& ucSpalte, _Out_ BYTE& ucInfo);
  BYTE __vectorcall LeseFeldDateiS(_In_ BYTE& ucTabelle, _In_ void* pvDatenSatz, _In_ BYTE& ucSpalte, _Out_ BYTE& ucInfo);
  void __vectorcall PositionAndern(BYTE& ucTabelle, unsigned long ulDSNummer, long& lDifferenz, long& lBufferPointer, char* pcBuffer);
  void __vectorcall PositionAndern(BYTE& ucTabelle, unsigned long ulDSNummer, long& lDifferenz, char* pcBuffer, bool bRollback);
  void __vectorcall DatenSatzRollback(_In_ STDSAndern& stDSAndern, _Inout_ long& lBufferPointer, _Inout_ char* pcBuffer, _Out_ BYTE& ucInfo);
	void __vectorcall DatenSatzRollback(_In_ STDSEinfugen& stDSEinfugen, _In_ STDBSatz* pstDBSatz, _Out_ BYTE& ucInfo);
  void __vectorcall DatenSatzRollback(_In_ STDSLoschen& stDSLoschen, _Inout_ long& lDifferenz, _Inout_ char* pcBuffer, _Out_ BYTE& ucInfo);
  bool __vectorcall AnderungBackup(VMBLOCK vDSDaten);
  void __vectorcall DatensatzBackup(_In_ STDSAndern& stDSAndern, _Out_ BYTE& ucInfo);
  void __vectorcall DatensatzBackup(_In_ STDSEinfugen& stDSEinfugen, _Out_ BYTE& ucInfo);
  void __vectorcall DatensatzBackup(_In_ STDSLoschen& stDSLoschen, _Out_ BYTE& ucInfo);
  BYTE __vectorcall DatenSatzSchreiben(_In_ STDSAndern& stDSAndern, _Out_ BYTE& ucInfo);
  BYTE __vectorcall DatenSatzSchreiben(_In_ STDSLoschen& stDSLoschen, _Out_ BYTE& ucInfo);
	BYTE __vectorcall DatenSatzSchreiben(STDSEinfugen& stDSEinfugen, BYTE& ucInfo);
  BYTE __vectorcall DSAlteFeldWerte(_Inout_ STDSLoschen& stDSLoschen, _Out_ BYTE& ucInfo);
  BYTE __vectorcall DSAlteFeldWerte(_Inout_ STDSAndern& stDSAndern, _Out_ BYTE& ucInfo);
	__forceinline BYTE __vectorcall FeldTyp(BYTE ucStatusSpalte);
  __forceinline void __vectorcall TTLErhohen(BYTE ucTabelle, void* pvDatenSatz, BYTE ucSpalte);
	__forceinline void __vectorcall ErstelleDatenFelder(BYTE ucStatusSpalte, ULONG& ulFeldLange, VMBLOCK& vbFeldWert);
  char __vectorcall FeldVergleich(BYTE ucStatusSpalte, STFeld& stFeld_1, STFeld& stFeld_2);
  char __vectorcall Komma4Vergleich(char* pcWert_1, char* pcWert_2);
  char __vectorcall Komma4_80Vergleich(char* pcWert_1, char* pcWert_2);
  char __vectorcall ZeitVergleich(char* pcWert_1, char* pcWert_2);
  void* __vectorcall BSTSuche(BYTE ucTabelle, BYTE ucBSTSpalte, STBaumKnoten* pstKnoten, STFeld& stSuchFeld);
  bool __vectorcall BSTSuchLoschen(BYTE ucTabelle, BYTE ucBSTSpalte, STBaumKnoten*& pstVorherigerKt, STBaumKnoten* pstKnoten, char& cKnoten, STFeld& stSuchFeld);
  void __vectorcall BSTEntfernen(BYTE ucTabelle, STBaumKnoten*& pstKnoten);
  void __vectorcall BSTLoschen(BYTE ucTabelle, BYTE ucWurzel, STBaumKnoten* pstVorherigerKt, char& cKnoten);
  void __vectorcall BSTAnfugen(BYTE ucTabelle, BYTE ucBSTSpalte, STBaumKnoten*& pstKnoten, void* pvDatenSatz);
  void __vectorcall BSTAnfugenS(BYTE ucTabelle, BYTE ucBSTSpalte, STBaumKnoten*& vpstKnoten, void* pvDatenSatz);
  void __vectorcall BSTAusgleichen(BYTE ucTabelle,  BYTE ucWurzel);
  void __vectorcall BSTKonstruktion(BYTE ucTabelle, BYTE ucBSTSpalte, STBaumKnoten*& pstKnoten, void** ppvDatenSatze, ULONG ulDatenSatz);
  void* __vectorcall BSTSuchEinfugen(BYTE ucTabelle, BYTE ucBSTSpalte, STBaumKnoten* pstKnoten, STFeld& stSuchFeld);
  BYTE __vectorcall BSTSpalte(BYTE& ucTabelle, BYTE ucWurzel);
	bool __vectorcall Hash_SHA(_In_ BCRYPT_ALG_HANDLE hCryptProvider, _In_ BYTE ucAlgID, _In_ PUCHAR pucHashDaten, _In_ ULONG ulBytes_HashDaten, _Inout_ BYTE& uc64Hash);
	bool __vectorcall EnCryptDatei(_In_ VMBLOCK vbPlainText, _Inout_ VMBLOCK& vbChipperFile, _Inout_ LARGE_INTEGER& liBytes);
	bool __vectorcall DeCryptDatei(_In_ VMBLOCK vbChipperFile, _Inout_ VMBLOCK& vbDecrypText, _Inout_ LARGE_INTEGER& liBytes);
	DWORD __vectorcall LeseDatei(_In_ HANDLE hDatei, _In_ LPVOID pvBuffer, _In_ DWORD dwBytes, _In_ DWORD dwPosition, _Out_ BYTE& ucInfo);
	DWORD __vectorcall SchreibeDatei(_In_ HANDLE hDatei, _In_ LPCVOID pvBuffer, _In_ DWORD dwBytes, _In_ DWORD dwPosition, _Out_ BYTE& ucInfo);
        
protected:
	void __vectorcall BenutzerAnmeldung(COProtokollServer* pRePagServer);
	void __vectorcall BenutzerAbmeldung(COProtokollServer* pRePagServer);
	void __vectorcall Sitzungsliste(COProtokollServer* pRePagServer);
	void __vectorcall Server2Abmeldung(COProtokollServer* pRePagServer);
	void __vectorcall Server2Anmeldung(COProtokollServer* pRePagServer);
	void __vectorcall ClientWechsel(COProtokollServer* pRePagServer);
	void __vectorcall Sitzungen(COProtokollServer* pRePagServer);
	void __vectorcall VirtualMemory(COProtokollServer* pRePagServer);
  void __vectorcall CoreConnect(COProtokollServer* pRePagServer);
  void __vectorcall CoreMemory(COProtokollServer* pRePagServer);
	void __vectorcall DBDatenSatzAndern(COProtokollServer* pRePagServer);
	void __vectorcall DBDatenSatzEinfugen(COProtokollServer* pRePagServer);
	void __vectorcall DBDatenSatzMaxEinfugen(COProtokollServer* pRePagServer);
	void __vectorcall DBDatenSatzLoschen(COProtokollServer* pRePagServer);
	void __vectorcall DBSynchron(COProtokollServer* pRePagServer);
  void __vectorcall DBEncryptInital(COProtokollServer* pRePagServer);
	HANDLE htSitzungGultig;
  HANDLE htDBCache;
  HANDLE htDBSynchron;
  HANDLE htDBAusgleichen;
	char c6Ausgleichen[6];
	char c6Optimieren[6];

  void __vectorcall FeldWert(_In_ BYTE ucTabelle, _In_ void* pvDatenSatz, _In_ BYTE ucSpalte, _In_ COProtokollServer* pRePagServer);
	void* __vectorcall FeldWert(_In_ BYTE ucTabelle, _In_ void* pvDatenSatz, _In_ BYTE ucSpalte, _Out_ void* pvFeldWert, _Out_ BYTE& ucInfo);
  COStringA* __vectorcall FeldWertString(_In_ BYTE ucTabelle, _In_ void* pvDatenSatz, _In_ BYTE ucSpalte, _Out_ COStringA* pasFeldWert, _Out_ BYTE& ucInfo);
  COComma4* __vectorcall FeldWertKomma4(_In_ BYTE ucTabelle, _In_ void* pvDatenSatz, _In_ BYTE ucSpalte, _Out_ COComma4* pk4FeldWert, _Out_ BYTE& ucInfo);
  COComma4_80* __vectorcall FeldWertKomma4_80(_In_ BYTE ucTabelle, _In_ void* pvDatenSatz, _In_ BYTE ucSpalte, _Out_ COComma4_80* pk4gFeldWert, _Out_ BYTE& ucInfo);
  COTime* __vectorcall FeldWertZeit(_In_ BYTE ucTabelle, _In_ void* pvDatenSatz, _In_ BYTE ucSpalte, _Out_ COTime* pzFeldWert, _Out_ BYTE& ucInfo);
  void __vectorcall FeldWertS(_In_ BYTE ucTabelle, _In_ void* pvDatenSatz, _In_ BYTE ucSpalte, _In_ COProtokollServer* pRePagServer);
  void* __vectorcall FeldWertS(_In_ BYTE ucTabelle, _In_ void* pvDatenSatz, _In_ BYTE ucSpalte, _Out_ void* pvFeldWert, _Out_ BYTE& ucInfo);
  COStringA* __vectorcall FeldWertStringS(_In_ BYTE ucTabelle, _In_ void* pvDatenSatz, _In_ BYTE ucSpalte, _Out_ COStringA* pasFeldWert, _Out_ BYTE& ucInfo);
  COComma4* __vectorcall FeldWertKomma4S(_In_ BYTE ucTabelle, _In_ void* pvDatenSatz, _In_ BYTE ucSpalte, _Out_ COComma4* pk4FeldWert, _Out_ BYTE& ucInfo);
  COComma4_80* __vectorcall FeldWertKomma4_80S(_In_ BYTE ucTabelle, _In_ void* pvDatenSatz, _In_ BYTE ucSpalte, _Out_ COComma4_80* pk4gFeldWert, _Out_ BYTE& ucInfo);
  COTime* __vectorcall FeldWertZeitS(_In_ BYTE ucTabelle, _In_ void* pvDatenSatz, _In_ BYTE ucSpalte, _Out_ COTime* pzFeldWert, _Out_ BYTE& ucInfo);
  BYTE __vectorcall TabSuchen(_In_ BYTE ucTabelle, _In_ BYTE ucSuchSpalte, _In_ COStringA* vasDBParam, _In_ COProtokollServer* pRePagServer);
	void* __vectorcall ErsterDatenSatz(BYTE ucTabelle);
	void __vectorcall ErsterDatenSatz(STDSAndern& stDSAndern);
	void __vectorcall ErsterDatenSatz(STDSLoschen& stDSLoschen);
	void __vectorcall NachsterDatenSatz(BYTE ucTabelle, void*& pvDatenSatz);
	void __vectorcall NachsterDatenSatz(STDSAndern& stDSAndern);
	void __vectorcall NachsterDatenSatz(STDSLoschen& stDSLoschen);
	void __vectorcall DatenSatzEnde(BYTE ucTabelle);
	void __vectorcall DatenSatzEnde(STDSAndern& stDSAndern);
	void __vectorcall DatenSatzEnde(STDSLoschen& stDSLoschen);
  void __vectorcall FelderErstellen(STDSAndern& stDSAndern);
  void __vectorcall FelderErstellen_DSErhalten(STDSAndern& stDSAndern);
  void __vectorcall FelderErstellen(STDSEinfugen& stDSEinfugen);
  void __vectorcall FelderErstellen(STDSLoschen& stDSLoschen);
  BYTE __vectorcall TabelleAndern(_In_ STDSAndern& stDSAndern, _Out_ BYTE& ucInfo);
	BYTE __vectorcall TabelleAndern(_In_ STDSEinfugen& stDSEinfugen, _Out_ BYTE& ucInfo);
  BYTE __vectorcall TabelleAndern(_In_ STDSLoschen& stDSLoschen, _Out_ BYTE& ucInfo);
  void __vectorcall AnderungRollback(_In_ STDSAndern& stDSAndern, _Out_ BYTE& ucInfo);
  void __vectorcall AnderungRollback(_In_ STDSEinfugen& stDSEinfugen, _Out_ BYTE& ucInfo);
  void __vectorcall AnderungRollback(_In_ STDSLoschen& stDSLoschen, _Out_ BYTE& ucInfo);
  void __vectorcall FelderLoschen(STDSEinfugen& stDSEinfugen);
  void __vectorcall FelderLoschen(STDSAndern& stDSAndern);
  void __vectorcall FelderLoschen(STDSLoschen& stDSLoschen);
	void __vectorcall AnderungFreigeben(BYTE ucTabelle);
	void __vectorcall AnderungFreigeben(STDSAndern& stDSAndern);
	void __vectorcall AnderungFreigeben(STDSEinfugen& stDSEinfugen);
	void __vectorcall AnderungFreigeben(STDSLoschen& stDSLoschen);
	BYTE* __vectorcall TabStatusSpalten(BYTE ucTabelle);
	BYTE __vectorcall TabSpaltenAnzahl(BYTE ucTabelle);
	unsigned long __vectorcall TabDSAnzahl(BYTE ucTabelle);
	BYTE __vectorcall BSTSuche(_In_ STDSAndern& stDSAndern, _In_ BYTE ucWurzel, _In_ void* pvDaten, _Out_ BYTE& ucInfo);
  BYTE __vectorcall BSTSuche(_In_ BYTE ucTabelle, _In_ BYTE ucWurzel, _Out_ void*& pvDatenSatz, _In_ void* pvDaten, _Out_ BYTE& ucInfo);
	BYTE __vectorcall BSTSuche(_In_ STDSAndern& stDSAndern, _In_ BYTE ucWurzel, _In_ COStringA* pasString, _Out_ BYTE& ucInfo);
  BYTE __vectorcall BSTSuche(_In_ BYTE ucTabelle, _In_ BYTE ucWurzel, _Out_ void*& pvDatenSatz, _In_ COStringA* pasString, _Out_ BYTE& ucInfo);
	void __vectorcall BSTSucheAnfang(BYTE ucTabelle);
	void __vectorcall BSTSucheAnfang(STDSAndern& stDSAndern);
	void __vectorcall BSTSucheAnfang(STDSEinfugen& stDSEinfugen);
	void __vectorcall BSTSucheEnde(BYTE ucTabelle);
	void __vectorcall BSTSucheEnde(STDSAndern& stDSAndern);
	void __vectorcall BSTSucheEnde(STDSEinfugen& stDSEinfugen);
  BYTE __vectorcall Parsen(BYTE& ucEnthalten, BYTE& ucWurzel, BYTE ucTabelle, BYTE ucSuchSpalte, COStringA* vasDBParam, COProtokollServer* pRePagServer);
  void __vectorcall FeldAndern(STDSAndern& stDSAndern, BYTE ucSpalte, COProtokollServer* pRePagServer);
  void __vectorcall FeldEinfugen(STDSEinfugen& stDSEinfugen, BYTE ucSpalte, COProtokollServer* pRePagServer);
	STAES_CryptKeys* av16DBAES_CryptKeys;
	BCRYPT_ALG_HANDLE hDBCryptSHA_256;
	BCRYPT_ALG_HANDLE hDBCryptSHA_384;
	BCRYPT_ALG_HANDLE hDBCryptSHA_512;
  BCRYPT_ALG_HANDLE hDBCryptRandom;

public:
  bool __vectorcall COBasisServerV(_In_ HRSRC hresBankTabellen, char* pcDatabasePath);
  VMEMORY __vectorcall COFreiV(void);
  bool __vectorcall BenutzerGultig(COProtokollServer* pRePagServer);
	bool __vectorcall RechteKontrolle(COProtokollServer* pRePagServer, BYTE ucRechte);
	DWORD __vectorcall WSASenden_Overlapped(COProtokollServer* pRePagServer, WSABUF& wsaBuffer);
	DWORD __vectorcall WSAEmpfangen_Overlapped(COProtokollServer* pRePagServer, WSABUF& wsaBuffer);
	void (__vectorcall *pfnAufgabeExtern)(COProtokollServer*, USHORT&, USHORT&);
	void (__vectorcall *pfnAufgabeIntern)(COProtokollServer*, USHORT&);
  bool bServer_2;	
  BOOL BDoppel;
  COStringA asName;
  //COStringA asHostName;
  STServer stServer;
  STServer stCoreServer;
#ifndef HCORE
  STServer stLoginServer;
	STServer stAdminServer;
  STServer* vstProgServer;
#endif
	//char c46Eigene_IPAdresse_IV6[46];

  BYTE ucTabAnzahl;
  HANDLE* phthDBTabellen;
  VMEMORY vmDBFelder;
	CRITICAL_SECTION csDBEngine;
  BYTE __vectorcall LeseIndex(_In_ BYTE ucTabelle);
  void __vectorcall CacheLoschen(bool bGesamt);
  BYTE __vectorcall DatenSatzAndern(COProtokollServer* pRePagServer);
  BYTE __vectorcall DatenSatzAndern(COProtokoll* pRePagServer, unsigned long& ulBytes);
  BYTE __vectorcall DatenSatzEinfugen(COProtokoll* pRePagServer);
  BYTE __vectorcall DatenSatzMaxEinfugen(COProtokollServer* pRePagServer, STFeld& stMaxFeld);
  void __vectorcall MaxFeld(_In_ STDSEinfugen& stDSEinfugen, _Out_ BYTE& ucInfo, _Inout_ STFeld& stMaxFeld, _In_ BYTE ucMaxSpalte);
  BYTE __vectorcall DatenSatzLoschen(COProtokoll* pRePagServer);
  void __vectorcall SynchronDatenBank(COProtokollServer* pRePagServer);
	void __vectorcall DBStartOptimierung(COProtokollServer* pRePagServer);
	void __vectorcall DBAusgleichen(COProtokollServer* pRePagServer);
	void __vectorcall SetzZeitAusgleichen(_In_z_ VMBLOCK vbZeit, _In_ ULONG& ulBytes);
	void __vectorcall SetzZeitOptimieren(_In_z_ VMBLOCK vbZeit, _In_ ULONG& ulBytes);
  void (__vectorcall *pfnTimerStart)(void);
	void(__vectorcall *pfnDBInitalisieren)(void);

};
//-------------------------------------------------------------------------------------------------------------------------------------------
extern COList* vthlstBenutzer;
extern COList* vthlstCore;
extern VMEMORY vmServer;
extern VMEMORY vmProtokoll;
extern HANDLE hTimerQueue;
extern char pcServiceSchlussel[];
extern COBasisServer* pBasisServer;
//-------------------------------------------------------------------------------------------------------------------------------------------
