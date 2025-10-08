/******************************************************************************
MIT License

Copyright(c) 2025 René Pagel

Filename: OBasisServer.cpp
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
#include "time.h"
#include "immintrin.h"
//-------------------------------------------------------------------------------------------------------------------------------------------
#define _Benutzer ((STBenutzer*)vthlstBenutzer->Element(pvIterator))
#define _Core ((STCore*)vthlstCore->Element(pvIterator))
//#define DB_SpinCount 4000
COList* vthlstBenutzer;
COList* vthlstCore;
STTHSitzGultig* thstSitzGultig = nullptr;
STTHServerSocket_IV4* thstServerSocket_IV4;
STTHServerSocket_IV6* thstServerSocket_IV6;
VMEMORY vmServer;
VMEMORY vmProtokoll;
HANDLE hTimerQueue;
COBasisServer* pBasisServer;

EXCEPTION exFehler;
BYTE ucFehler;
char cKeinLoschzugriff[] = "Kein Löschzugriff auf: ";
char cKeinSchreibzugriff[] = "Kein Schreibzugriff auf: ";
char cKeinLesezugriff[] = "Kein Lesezugriff auf: ";
char cDBEngine[] = "DBEngine ";
//-------------------------------------------------------------------------------------------------------------------------------------------
bool __vectorcall COBasisServer::COBasisServerV(_In_ HRSRC hresBankTabellen, char* pcDatabasePath)
{
	pBasisServer = this;

#ifdef HCORE
	vmProtokoll = InitVirtualMem(true, false, "Protocol");
#else
	vmProtokoll = InitVirtualMem(true, "Protocol");
#endif
	hTimerQueue = CreateTimerQueue();

	BCryptOpenAlgorithmProvider(&hDBCryptRandom, BCRYPT_RNG_ALGORITHM, NULL, 0);
	BCryptOpenAlgorithmProvider(&hDBCryptSHA_256, BCRYPT_SHA256_ALGORITHM, NULL, 0);
	BCryptOpenAlgorithmProvider(&hDBCryptSHA_384, BCRYPT_SHA384_ALGORITHM, NULL, 0);
	BCryptOpenAlgorithmProvider(&hDBCryptSHA_512, BCRYPT_SHA512_ALGORITHM, NULL, 0);

#ifdef HCORE
	vmDBFelder = InitVirtualMem(false, false, "Database");
	vthlstCore = COListV(vmServer, true, DB_SpinCount);
#else
	vthlstBenutzer = COListV(vmServer, true, DB_SpinCount);
	vmDBFelder = InitVirtualMem(false, "Database");

	Cryptography();

	av16DBAES_CryptKeys = (STAES_CryptKeys*)VMBlockA(vmServer, sizeof(STAES_CryptKeys), 16);
	((FnDatabaseKey*)vbProgInternA)[FN_DATABASEKEY]("Test", "Test", av16DBAES_CryptKeys->bit128Vector,
																									av16DBAES_CryptKeys->uc256EncryptKey, av16DBAES_CryptKeys->uc256DecryptKey);

	InitializeCriticalSectionAndSpinCount(&stAdminServer.csServer, DB_SpinCount);
#endif

	COStream* vsmStream = nullptr; HANDLE hDatei; BYTE ucInfo;
	BYTE ucDatabase_Lange = (BYTE)StrLength(pcDatabasePath);
	vasExternDateipfad = COStringAV(vmDBFelder, pcDatabasePath); *vasExternDateipfad += "Files\\";

	vsmStream = COStreamV(false);
	vsmStream->Write(LoadResource(NULL, hresBankTabellen), SizeofResource(NULL, hresBankTabellen));
	vsmStream->SetPosition(0, STM_POS_ANFANG);

	vsmStream->Read(&ucTabAnzahl, BY_BYTE);
	vstTabellen = (STTabelle*)VMBlock(vmDBFelder, sizeof(STTabelle) * ucTabAnzahl);
	vplLetztePositionTab = (PLONG)VMBlock(vmDBFelder, BY_LONG * ucTabAnzahl);
#ifndef _64bit
	phthDBTabellen = (HANDLE*)VMBlock((ucTabAnzahl + 1) * 4);
#else
	phthDBTabellen = (HANDLE*)VMBlock((ucTabAnzahl + 1) * 8);
#endif
	phthDBTabellen[ucTabAnzahl] = CreateEvent(NULL, false, false, NULL);
	COStringA* vasName = COStringAV();

	for(BYTE ucTabelle = 0; ucTabelle < ucTabAnzahl; ucTabelle++){
		vsmStream->Read(&vstTabellen[ucTabelle].ucAttribute, BY_BYTE);
		vsmStream->Read(&vstTabellen[ucTabelle].ucSpalten, BY_BYTE);
		vsmStream->ReadStringA(vasName, FT_SHORTSTR);

		if(vstTabellen[ucTabelle].ucAttribute & AT_CRYPT){
			LARGE_INTEGER liBytes; BYTE uc4PlainText[4]; VMBLOCK vbChipperText = nullptr; COStringA asDBDatei_NonCrypt; VMBLOCK vbPlainText;

			vstTabellen[ucTabelle].vbDateiName_dbd = VMBlock(vmServer, ucDatabase_Lange + vasName->Length() + 9);
			MemCopy(vstTabellen[ucTabelle].vbDateiName_dbd, pcDatabasePath, ucDatabase_Lange);
			MemCopy(&vstTabellen[ucTabelle].vbDateiName_dbd[ucDatabase_Lange], vasName->c_Str(), vasName->Length());
			MemCopy(&vstTabellen[ucTabelle].vbDateiName_dbd[ucDatabase_Lange + vasName->Length()], ".dbd.aes", 9);

			if(INVALID_HANDLE_VALUE != (hDatei = CreateFile(vstTabellen[ucTabelle].vbDateiName_dbd, GENERIC_WRITE, 0, NULL, OPEN_EXISTING,
																											FILE_ATTRIBUTE_NORMAL | FILE_FLAG_WRITE_THROUGH, NULL))){
				if(!GetFileSizeEx(hDatei, &liBytes)){ CloseHandle(hDatei); return false; }
				if(liBytes.LowPart == 0){
					if(!EnCryptDatei((VMBLOCK)uc4PlainText, vbChipperText, liBytes)){ VMFrei(vbChipperText); CloseHandle(hDatei); return false; }
					if(SchreibeDatei(hDatei, vbChipperText, liBytes.LowPart, 0, ucInfo)){ VMFrei(vbChipperText); CloseHandle(hDatei); return false; }
					VMFrei(vbChipperText);
				}
				CloseHandle(hDatei);
			}
			else{
				asDBDatei_NonCrypt = vstTabellen[ucTabelle].vbDateiName_dbd; asDBDatei_NonCrypt.ShortRight(4);

				if(INVALID_HANDLE_VALUE != (hDatei = CreateFile(asDBDatei_NonCrypt.c_Str(), GENERIC_WRITE | GENERIC_READ, 0, NULL, OPEN_EXISTING,
																												FILE_ATTRIBUTE_NORMAL | FILE_FLAG_WRITE_THROUGH, NULL))){
					if(!GetFileSizeEx(hDatei, &liBytes)){ CloseHandle(hDatei); return false; }
				  vbPlainText = VMBlock(liBytes.LowPart);
					if(LeseDatei(hDatei, vbPlainText, liBytes.LowPart, 0, ucInfo)){ VMFrei(vbPlainText); CloseHandle(hDatei); return false; }
					
					if(!EnCryptDatei(vbPlainText, vbChipperText, liBytes)){ VMFrei(vbPlainText); VMFrei(vbChipperText); CloseHandle(hDatei); return false; }
					if(SchreibeDatei(hDatei, vbChipperText, liBytes.LowPart, 0, ucInfo)){ VMFrei(vbPlainText); VMFrei(vbChipperText); CloseHandle(hDatei); return false; }
					VMFrei(vbPlainText); VMFrei(vbChipperText); CloseHandle(hDatei);

					MoveFileEx(asDBDatei_NonCrypt.c_Str(), vstTabellen[ucTabelle].vbDateiName_dbd, MOVEFILE_REPLACE_EXISTING);
				}
				else return false;
			}

			vstTabellen[ucTabelle].vbDateiName_dbi = VMBlock(vmServer, ucDatabase_Lange + vasName->Length() + 9);
			MemCopy(vstTabellen[ucTabelle].vbDateiName_dbi, pcDatabasePath, ucDatabase_Lange);
			MemCopy(&vstTabellen[ucTabelle].vbDateiName_dbi[ucDatabase_Lange], vasName->c_Str(), vasName->Length());
			MemCopy(&vstTabellen[ucTabelle].vbDateiName_dbi[ucDatabase_Lange + vasName->Length()], ".dbi.aes", 9);

			if(INVALID_HANDLE_VALUE != (hDatei = CreateFile(vstTabellen[ucTabelle].vbDateiName_dbi, GENERIC_WRITE, 0, NULL, OPEN_EXISTING,
																											FILE_ATTRIBUTE_NORMAL | FILE_FLAG_WRITE_THROUGH, NULL))){
				if(!GetFileSizeEx(hDatei, &liBytes)){ CloseHandle(hDatei); return false; }
				if(liBytes.LowPart == 4){
					((UINT*)uc4PlainText)[0] = 0; vbChipperText = nullptr;
					if(!EnCryptDatei((VMBLOCK)uc4PlainText, vbChipperText, liBytes)){ VMFrei(vbChipperText); CloseHandle(hDatei); return false; }
					if(SchreibeDatei(hDatei, vbChipperText, liBytes.LowPart, 0, ucInfo)){ VMFrei(vbChipperText); CloseHandle(hDatei); return false; }
					VMFrei(vbChipperText);
				}
				CloseHandle(hDatei);
			}
			else{
				asDBDatei_NonCrypt = vstTabellen[ucTabelle].vbDateiName_dbi; asDBDatei_NonCrypt.ShortRight(4);

				if(INVALID_HANDLE_VALUE != (hDatei = CreateFile(asDBDatei_NonCrypt.c_Str(), GENERIC_WRITE | GENERIC_READ, 0, NULL, OPEN_EXISTING,
																												FILE_ATTRIBUTE_NORMAL | FILE_FLAG_WRITE_THROUGH, NULL))){
					if(!GetFileSizeEx(hDatei, &liBytes)){ CloseHandle(hDatei); return false; }
					vbPlainText = VMBlock(liBytes.LowPart);
					if(LeseDatei(hDatei, vbPlainText, liBytes.LowPart, 0, ucInfo)){ VMFrei(vbPlainText); CloseHandle(hDatei); return false; }

					if(!EnCryptDatei(vbPlainText, vbChipperText, liBytes)){ VMFrei(vbPlainText); VMFrei(vbChipperText); CloseHandle(hDatei); return false; }
					if(SchreibeDatei(hDatei, vbChipperText, liBytes.LowPart, 0, ucInfo)){ VMFrei(vbPlainText); VMFrei(vbChipperText); CloseHandle(hDatei); return false; }
					VMFrei(vbPlainText); VMFrei(vbChipperText); CloseHandle(hDatei);

					MoveFileEx(asDBDatei_NonCrypt.c_Str(), vstTabellen[ucTabelle].vbDateiName_dbi, MOVEFILE_REPLACE_EXISTING);
				}
				else return false;
			}

			vstTabellen[ucTabelle].vbDateiName_tmd = VMBlock(vmServer, ucDatabase_Lange + vasName->Length() + 9);
			MemCopy(vstTabellen[ucTabelle].vbDateiName_tmd, pcDatabasePath, ucDatabase_Lange);
			MemCopy(&vstTabellen[ucTabelle].vbDateiName_tmd[ucDatabase_Lange], vasName->c_Str(), vasName->Length());
			MemCopy(&vstTabellen[ucTabelle].vbDateiName_tmd[ucDatabase_Lange + vasName->Length()], ".tmd.aes", 9);

			vstTabellen[ucTabelle].vbDateiName_tmi = VMBlock(vmServer, ucDatabase_Lange + vasName->Length() + 9);
			MemCopy(vstTabellen[ucTabelle].vbDateiName_tmi, pcDatabasePath, ucDatabase_Lange);
			MemCopy(&vstTabellen[ucTabelle].vbDateiName_tmi[ucDatabase_Lange], vasName->c_Str(), vasName->Length());
			MemCopy(&vstTabellen[ucTabelle].vbDateiName_tmi[ucDatabase_Lange + vasName->Length()], ".tmi.aes", 9);
		}
		else{
			vstTabellen[ucTabelle].vbDateiName_dbd = VMBlock(vmServer, ucDatabase_Lange + vasName->Length() + 5);
			MemCopy(vstTabellen[ucTabelle].vbDateiName_dbd, pcDatabasePath, ucDatabase_Lange);
			MemCopy(&vstTabellen[ucTabelle].vbDateiName_dbd[ucDatabase_Lange], vasName->c_Str(), vasName->Length());
			MemCopy(&vstTabellen[ucTabelle].vbDateiName_dbd[ucDatabase_Lange + vasName->Length()], ".dbd", 5);

			vstTabellen[ucTabelle].vbDateiName_dbi = VMBlock(vmServer, ucDatabase_Lange + vasName->Length() + 5);
			MemCopy(vstTabellen[ucTabelle].vbDateiName_dbi, pcDatabasePath, ucDatabase_Lange);
			MemCopy(&vstTabellen[ucTabelle].vbDateiName_dbi[ucDatabase_Lange], vasName->c_Str(), vasName->Length());
			MemCopy(&vstTabellen[ucTabelle].vbDateiName_dbi[ucDatabase_Lange + vasName->Length()], ".dbi", 5);

			vstTabellen[ucTabelle].vbDateiName_tmd = VMBlock(vmServer, ucDatabase_Lange + vasName->Length() + 5);
			MemCopy(vstTabellen[ucTabelle].vbDateiName_tmd, pcDatabasePath, ucDatabase_Lange);
			MemCopy(&vstTabellen[ucTabelle].vbDateiName_tmd[ucDatabase_Lange], vasName->c_Str(), vasName->Length());
			MemCopy(&vstTabellen[ucTabelle].vbDateiName_tmd[ucDatabase_Lange + vasName->Length()], ".tmd", 5);

			vstTabellen[ucTabelle].vbDateiName_tmi = VMBlock(vmServer, ucDatabase_Lange + vasName->Length() + 5);
			MemCopy(vstTabellen[ucTabelle].vbDateiName_tmi, pcDatabasePath, ucDatabase_Lange);
			MemCopy(&vstTabellen[ucTabelle].vbDateiName_tmi[ucDatabase_Lange], vasName->c_Str(), vasName->Length());
			MemCopy(&vstTabellen[ucTabelle].vbDateiName_tmi[ucDatabase_Lange + vasName->Length()], ".tmi", 5);
		}

		vstTabellen[ucTabelle].vucStatusSpalten = (PBYTE)VMBlock(vmDBFelder, vstTabellen[ucTabelle].ucSpalten);
		vsmStream->Read(vstTabellen[ucTabelle].vucStatusSpalten, vstTabellen[ucTabelle].ucSpalten);

		vstTabellen[ucTabelle].ucLetztesSortierFeld = 0;
		vstTabellen[ucTabelle].ucWurzeln = 0;
		for(BYTE ucSpalte = 0; ucSpalte < vstTabellen[ucTabelle].ucSpalten; ucSpalte++){
			//if(vstTabellen[ucTabelle].vucStatusSpalten[ucSpalte] > FT_SORTDOWN) vstTabellen[ucTabelle].ucLetztesSortierFeld = ucSpalte;
			if(vstTabellen[ucTabelle].vucStatusSpalten[ucSpalte] >= FT_SORTDOWN)	vstTabellen[ucTabelle].ucLetztesSortierFeld = ucSpalte;
			else break;
			if(vstTabellen[ucTabelle].vucStatusSpalten[ucSpalte] & FT_KEY) vstTabellen[ucTabelle].ucWurzeln++;
		}
#ifndef _64bit
		vstTabellen[ucTabelle].vpstWurzel = (STBaumKnoten**)VMBlock(vmDBFelder, vstTabellen[ucTabelle].ucWurzeln * 4);
#else
		vstTabellen[ucTabelle].vpstWurzel = (STBaumKnoten**)VMBlock(vmDBFelder, vstTabellen[ucTabelle].ucWurzeln * 8);
#endif
		STTHDBCacheStart* thstDBCacheStart = (STTHDBCacheStart*)VMBlock(sizeof(STTHDBCacheStart));
		thstDBCacheStart->ucTabelle = ucTabelle;
		thstDBCacheStart->hThread = CreateThread(NULL, 0, thDBCacheStart, thstDBCacheStart, CREATE_SUSPENDED, NULL);
		phthDBTabellen[ucTabelle] = thstDBCacheStart->hThread;
		SetThreadPriority(thstDBCacheStart->hThread, THREAD_PRIORITY_NORMAL);
	}
	VMFreiV(vsmStream);  VMFreiV(vasName);
	pfnDBInitalisieren = nullptr;
	vthlBckAusgang = COListV(vmServer, true, DB_SpinCount);

	InitializeCriticalSectionAndSpinCount(&csDBSynchron, DB_SpinCount);
	vthstDBSynchron = (STTHDBSynchron*)VMBlock(vmServer, sizeof(STTHDBSynchron));
	vthstDBSynchron->bEnde = false;
	vthstDBSynchron->hThread = CreateThread(NULL, 0, thDBSynchron, vthstDBSynchron, CREATE_SUSPENDED, NULL);
	SetThreadPriority(vthstDBSynchron->hThread, THREAD_PRIORITY_ABOVE_NORMAL);

	vthstDBCacheLoschen = (STTHDBCacheLoschen*)VMBlock(vmServer, sizeof(STTHDBCacheLoschen));
	vthstDBCacheLoschen->bEnde = false;
	vthstDBCacheLoschen->hThread = CreateThread(NULL, 0, thDBCacheLoschen, vthstDBCacheLoschen, CREATE_SUSPENDED, NULL);
	SetThreadPriority(vthstDBCacheLoschen->hThread, THREAD_PRIORITY_IDLE);

	InitializeCriticalSectionAndSpinCount(&csDBEngine, DB_SpinCount);

	return true;
}
//-------------------------------------------------------------------------------------------------------------------------------------------
VMEMORY __vectorcall COBasisServer::COFreiV(void)
{
#ifndef HCORE
	if(thstSitzGultig){
		thstSitzGultig->bEnde = true; ResumeThread(thstSitzGultig->hThread);
		CloseHandle(thstSitzGultig->hThread); VMFrei(vmServer, thstSitzGultig);
	}
#endif
 
	vthstDBSynchron->bEnde = true; ResumeThread(vthstDBSynchron->hThread);
	CloseHandle(vthstDBSynchron->hThread); VMFrei(vmServer, vthstDBSynchron);
	DeleteCriticalSection(&csDBSynchron);
	vthstDBCacheLoschen->bEnde = true; ResumeThread(vthstDBCacheLoschen->hThread);
	CloseHandle(vthstDBCacheLoschen->hThread); VMFrei(vmServer, vthstDBCacheLoschen);
	VMFreiV(vasExternDateipfad);
	DeleteCriticalSection(&csDBEngine);

	void* pvDatenSatz;
	for(BYTE ucTabelle = 0; ucTabelle < ucTabAnzahl; ucTabelle++){
		pvDatenSatz = vstTabellen[ucTabelle].vlTabelle->IteratorToBegin();
		while(pvDatenSatz){
			DeleteCriticalSection(&((STDBSatz*)vstTabellen[ucTabelle].vlTabelle->Element(pvDatenSatz))->csDatensatz);
			VMFrei(vmServer, vstTabellen[ucTabelle].vbDateiName_dbd);  VMFrei(vmServer, vstTabellen[ucTabelle].vbDateiName_dbi);
			VMFrei(vstTabellen[ucTabelle].vbDateiName_dbd); VMFrei(vstTabellen[ucTabelle].vbDateiName_dbi);
			VMFrei(vstTabellen[ucTabelle].vbDateiName_tmd); VMFrei(vstTabellen[ucTabelle].vbDateiName_tmi);
			VMFrei(vmDBFelder, vstTabellen[ucTabelle].vpstWurzel);
			VMFreiV(vstTabellen[ucTabelle].vlTabelle);
			vstTabellen[ucTabelle].vlTabelle->NextElement(pvDatenSatz);
		}
		DeleteCriticalSection(&vstTabellen[ucTabelle].csTabelle);
	}
	FreeVirtualMem(vmDBFelder);

	thstServerSocket_IV4->bEnde = true;
	SOCKET csSocket_IV4 = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP); sockaddr_in addrService_IV4;
	thstServerSocket_IV6->bEnde = true;
	SOCKET csSocket_IV6 = socket(AF_INET6, SOCK_STREAM, IPPROTO_TCP); sockaddr_in6 addrService_IV6;

	//if(!stServer.bServer_2) addrService_IV4.sin_addr.s_addr = stServer.ulSockaddrIV4_1;
	//else addrService_IV4.sin_addr.s_addr = stServer.ulSockaddrIV4_2;

	addrService_IV6.sin6_port = htons(stServer.usPort);
	addrService_IV6.sin6_family = AF_INET6;
	connect(csSocket_IV6, (SOCKADDR*)&addrService_IV6, sizeof(addrService_IV6));
	closesocket(csSocket_IV6);

	addrService_IV4.sin_port = htons(stServer.usPort);
	addrService_IV4.sin_family = AF_INET;
	connect(csSocket_IV4, (SOCKADDR*)&addrService_IV4, sizeof(addrService_IV4));
	closesocket(csSocket_IV4);
 
#ifndef HCORE
	void* pvIterator = vthlstBenutzer->ThIteratorToBegin_Lock();
	while(pvIterator){
		//VMFrei(vmServer, _Benutzer->stSchlussel_Daten.av16AES_CryptKeys);
		VMFrei(vmServer, _Benutzer->stSockAdresse.vbSockaddr);
		VMFreiV(_Benutzer->vzAnmeldung); VMFreiV(_Benutzer->vzLetzteAktion); 
		vthlstBenutzer->DeleteFirstElement(pvIterator, true);
	}
	vthlstBenutzer->ThIteratorEnd();
#else
	void* pvIterator = vthlstCore->ThIteratorToBegin_Lock();
	while(pvIterator){
		//VMFrei(vmServer, _Core->stSchlussel_Daten.av16AES_CryptKeys);
		//VMFrei(vmServer, _Core->stSockAdresse.vbSockaddr);
		VMFreiV(_Core->vzLetzteAktion);
		vthlstCore->DeleteFirstElement(pvIterator, true);
	}
	vthlstCore->ThIteratorEnd();
#endif

	DeleteTimerQueueEx(hTimerQueue, INVALID_HANDLE_VALUE);

#ifndef HCORE
	DeleteCriticalSection(&stAdminServer.csServer);
	VMFrei(vmServer, av16DBAES_CryptKeys); VMFrei(vmServer, vbProgInternA);
#endif

	BCryptCloseAlgorithmProvider(hDBCryptRandom, NULL);
	BCryptCloseAlgorithmProvider(hDBCryptSHA_256, NULL);
	BCryptCloseAlgorithmProvider(hDBCryptSHA_384, NULL);
	BCryptCloseAlgorithmProvider(hDBCryptSHA_512, NULL);

	WSACleanup();
	FreeVirtualMem(vmProtokoll);
	return vmServer;
}
//------------------------------------------------------------------------------------------------------------------------------------------
bool __vectorcall COBasisServer::Hash_SHA(_In_ BCRYPT_ALG_HANDLE hCryptProvider, _In_ BYTE ucAlgID, _In_ PUCHAR pucHashDaten, _In_ ULONG ulBytes_HashDaten,
																			 _Inout_ BYTE& uc64Hash)
{
	BCRYPT_HASH_HANDLE hHash = nullptr; PUCHAR pucHashObject = nullptr; ULONG ulBytes = 0; DWORD dwHashObject;

	if(BCryptGetProperty(hCryptProvider, BCRYPT_OBJECT_LENGTH, (PUCHAR)&dwHashObject, 4, &ulBytes, 0)) goto Fehler;
	pucHashObject = (PUCHAR)VMBlock(dwHashObject);
	if(BCryptCreateHash(hCryptProvider, &hHash, pucHashObject, dwHashObject, NULL, 0, 0)) goto Fehler;
	if(BCryptHashData(hHash, pucHashDaten, ulBytes_HashDaten, 0)) goto Fehler;

	switch(ucAlgID){
		case SHA_128 : if(BCryptFinishHash(hHash, &uc64Hash, 16, 0)) goto Fehler;
									 break;
		case SHA_256 : if(BCryptFinishHash(hHash, &uc64Hash, 32, 0)) goto Fehler;
									 break;
		case SHA_384 : if(BCryptFinishHash(hHash, &uc64Hash, 48, 0)) goto Fehler;
									 break;
		case SHA_512 : if(BCryptFinishHash(hHash, &uc64Hash, 64, 0)) goto Fehler;
									 break;
	}

	BCryptDestroyHash(hHash); VMFreiS(pucHashObject);
	return true;

Fehler:
	if(hHash) BCryptDestroyHash(hHash);
	VMFreiS(pucHashObject);
	return false;
}
//------------------------------------------------------------------------------------------------------------------------------------------
bool __vectorcall COBasisServer::EnCryptDatei(_In_ VMBLOCK vbPlainText, _Inout_ VMBLOCK& vbChipperFile, _Inout_ LARGE_INTEGER& dwBytes)
{
	BYTE uc64Hash[64];
	ULONG ulEncryptBytes = dwBytes.LowPart + 32;
	VMBLOCK vbEncryptText = VMBlock(ulEncryptBytes);
	MemCopy(vbEncryptText, vbPlainText, dwBytes.LowPart);

	if(Is_RNGenerator()){
		BIT256 bit256Key;
#ifndef _64bit
		while(!_rdrand32_step(&((UINT*)bit256Key)[0]));
		while(!_rdrand32_step(&((UINT*)bit256Key)[1]));
		while(!_rdrand32_step(&((UINT*)bit256Key)[2]));
		while(!_rdrand32_step(&((UINT*)bit256Key)[3]));
		while(!_rdrand32_step(&((UINT*)bit256Key)[4]));
		while(!_rdrand32_step(&((UINT*)bit256Key)[5]));
		while(!_rdrand32_step(&((UINT*)bit256Key)[6]));
		while(!_rdrand32_step(&((UINT*)bit256Key)[7]));
#else
		while(!_rdrand64_step(&((unsigned __int64*)bit256Key)[0]));
		while(!_rdrand64_step(&((unsigned __int64*)bit256Key)[1]));
		while(!_rdrand64_step(&((unsigned __int64*)bit256Key)[2]));
		while(!_rdrand64_step(&((unsigned __int64*)bit256Key)[3]));
#endif
		MemCopy(&vbEncryptText[dwBytes.LowPart], bit256Key, BY_BIT256);
	}
	else BCryptGenRandom(hDBCryptRandom, (PUCHAR)vbEncryptText[dwBytes.LowPart], 32, 0);

	dwBytes.LowPart += 32;

	//AES_CBC_Encrypt(vbPlainText, vbEncryptText, dwBytes.LowPart, av16DBAES_CryptKeys->bit128Vector, av16DBAES_CryptKeys->uc256EncryptKey);
	VMBLOCK vbChipperText = AES_CBC_Encrypt(NULL, vbEncryptText, dwBytes.LowPart, av16DBAES_CryptKeys->bit128Vector, av16DBAES_CryptKeys->uc256EncryptKey);
	ZeroMem(vbEncryptText, ulEncryptBytes); VMFrei(vbEncryptText);

	//if(dwBytes.LowPart < 10240){ //TESTEN Grenzwerte ungetestet
		//vbChipperFile = VMBlock(dwBytes.LowPart + 32);
		//Hash_SHA(hDBCryptSHA_256, SHA_256, (PUCHAR)vbEncryptText, dwBytes.LowPart, *uc64Hash); dwBytes.LowPart -= 9;
		//MemCopy(vbChipperFile, &vbEncryptText[dwBytes.LowPart], 9);
		//MemCopy(&vbChipperFile[9], uc64Hash, 32);
		//MemCopy(&vbChipperFile[41], vbEncryptText, dwBytes.LowPart); dwBytes.LowPart += 41;
		//ZeroMem(vbEncryptText, dwBytes.LowPart - 32); VMFrei(vbEncryptText); ZeroMem(uc64Hash, 32);
	//}
	//else if(dwBytes.LowPart < 1024000){
	//  vbChipperFile = VMBlock(dwBytes.LowPart + 48);
	//  Hash_SHA(hDBCryptSHA_384, SHA_384, (PUCHAR)vbEncryptText, dwBytes.LowPart, *uc64Hash); dwBytes.LowPart -= 11;
	//  MemCopy(vbChipperFile, &vbEncryptText[dwBytes.LowPart], 11);
	//  MemCopy(&vbChipperFile[11], uc64Hash, 48);
	//  MemCopy(&vbChipperFile[59], vbEncryptText, dwBytes.LowPart); dwBytes.LowPart += 59;
	//  ZeroMem(vbEncryptText, dwBytes.LowPart - 48); VMFrei(vbEncryptText); ZeroMem(uc64Hash, 48);
	//}
	//else{
	//  vbChipperFile = VMBlock(dwBytes.LowPart + 64);
	//  Hash_SHA(hDBCryptSHA_512, SHA_512, (PUCHAR)vbEncryptText, dwBytes.LowPart, *uc64Hash); dwBytes.LowPart -= 15;
	//  MemCopy(vbChipperFile, &vbEncryptText[dwBytes.LowPart], 15);
	//  MemCopy(&vbChipperFile[15], uc64Hash, 64);
	//  MemCopy(&vbChipperFile[79], vbEncryptText, dwBytes.LowPart); dwBytes.LowPart += 79;
	//  ZeroMem(vbEncryptText, dwBytes.LowPart - 64); VMFrei(vbEncryptText); ZeroMem(uc64Hash, 64);
	//}
	vbChipperFile = VMBlock(dwBytes.LowPart + 64);
	Hash_SHA(hDBCryptSHA_512, SHA_512, (PUCHAR)vbChipperText, dwBytes.LowPart, *uc64Hash); dwBytes.LowPart -= 15;
	MemCopy(vbChipperFile, &vbChipperText[dwBytes.LowPart], 15);
	MemCopy(&vbChipperFile[15], uc64Hash, 64);
	MemCopy(&vbChipperFile[79], vbChipperText, dwBytes.LowPart); dwBytes.LowPart += 79;
	ZeroMem(vbChipperText, dwBytes.LowPart - 64); VMFrei(vbChipperText); ZeroMem(uc64Hash, 64);

	return true;
}
//------------------------------------------------------------------------------------------------------------------------------------------
bool __vectorcall COBasisServer::DeCryptDatei(_In_ VMBLOCK vbChipperFile, _Inout_ VMBLOCK& vbDecrypText, _Inout_ LARGE_INTEGER& dwBytes)
{
	char c80Temp[80]; BYTE uc64Hash[64];
	//if(dwBytes.LowPart < 10272){ //TESTEN Grenzwerte ungetestet
	//  MemCopy(c80Temp, vbChipperFile, 41); dwBytes.LowPart -= 41;
	//  MemCopy(vbChipperFile, &vbChipperFile[41], dwBytes.LowPart);
	//  MemCopy(&vbChipperFile[dwBytes.LowPart], c80Temp, 41); dwBytes.LowPart += 9;
	//  if(!Hash_SHA(hDBCryptSHA_256, SHA_256, (PBYTE)vbChipperFile, dwBytes.LowPart, *uc64Hash)){ ZeroMem(uc64Hash, 32); ZeroMem(c80Temp, 41); return false; }
	//  if(StrCompare((char*)uc64Hash, 32, &vbChipperFile[dwBytes.LowPart], 32)){ ZeroMem(uc64Hash, 32); ZeroMem(c80Temp, 41); return false; }
	//  ZeroMem(uc64Hash, 32); ZeroMem(c80Temp, 41);
	//}
	//else if(dwBytes.LowPart < 1024048){
	//  MemCopy(c80Temp, vbChipperFile, 59); dwBytes.LowPart -= 59;
	//  MemCopy(vbChipperFile, &vbChipperFile[59], dwBytes.LowPart);
	//  MemCopy(&vbChipperFile[dwBytes.LowPart], c80Temp, 59); dwBytes.LowPart += 11;
	//  if(!Hash_SHA(hDBCryptSHA_384, SHA_384, (PBYTE)vbChipperFile, dwBytes.LowPart, *uc64Hash)){ ZeroMem(uc64Hash, 48); ZeroMem(c80Temp, 59); return false; }
	//  if(StrCompare((char*)uc64Hash, 48, &vbChipperFile[dwBytes.LowPart], 48)){ ZeroMem(uc64Hash, 48); ZeroMem(c80Temp, 59); return false; }
	//  ZeroMem(uc64Hash, 48); ZeroMem(c80Temp, 59);
	//}
	//else{
	MemCopy(c80Temp, vbChipperFile, 79); dwBytes.LowPart -= 79;
	MemCopy(vbChipperFile, &vbChipperFile[79], dwBytes.LowPart);
	MemCopy(&vbChipperFile[dwBytes.LowPart], c80Temp, 79); dwBytes.LowPart += 15;
	if(!Hash_SHA(hDBCryptSHA_512, SHA_512, (PBYTE)vbChipperFile, dwBytes.LowPart, *uc64Hash)){ ZeroMem(uc64Hash, 64); ZeroMem(c80Temp, 79); return false; }
	if(StrCompare((char*)uc64Hash, 64, &vbChipperFile[dwBytes.LowPart], 64)){ ZeroMem(uc64Hash, 64); ZeroMem(c80Temp, 79); return false; }
	ZeroMem(uc64Hash, 64); ZeroMem(c80Temp, 79);
	//}
	//vbDecrypText = VMBlock(dwBytes.LowPart);
	//AES_CBC_Decrypt(vbChipperFile, vbDecrypText, dwBytes.LowPart, av16DBAES_CryptKeys->bit128Vector, av16DBAES_CryptKeys->uc256DecryptKey);

	vbDecrypText = AES_CBC_Decrypt(NULL, vbChipperFile, dwBytes.LowPart, av16DBAES_CryptKeys->bit128Vector, av16DBAES_CryptKeys->uc256DecryptKey);

	dwBytes.LowPart -= 32;
	return true;
}
//------------------------------------------------------------------------------------------------------------------------------------------
DWORD __vectorcall COBasisServer::LeseDatei(_In_ HANDLE hDatei, _In_ LPVOID pvBuffer, _In_ DWORD dwBytes, _In_ DWORD dwPosition, _Inout_ BYTE& ucInfo)
{
	DWORD dwLastError = 0, dwBytes_Gelesen;
	OVERLAPPED stOverlapped = {0}; stOverlapped.Offset = dwPosition; stOverlapped.hEvent = CreateEvent(NULL, false, false, NULL);
	if(!ReadFile(hDatei, pvBuffer, dwBytes, NULL, &stOverlapped)){
		dwLastError = GetLastError();
		if(dwLastError == ERROR_IO_PENDING){
			if(GetOverlappedResult(hDatei, &stOverlapped, &dwBytes_Gelesen, TRUE)) dwLastError = 0;
			else{ ucInfo = DB_DATEIFEHLER; dwLastError = GetLastError(); }
		}
		else ucInfo = DB_DATEIFEHLER;
	}
	CloseHandle(stOverlapped.hEvent); return dwLastError;
}
//------------------------------------------------------------------------------------------------------------------------------------------
DWORD __vectorcall COBasisServer::SchreibeDatei(_In_ HANDLE hDatei, _In_ LPCVOID pvBuffer, _In_ DWORD dwBytes, _In_ DWORD dwPosition, _Inout_ BYTE& ucInfo)
{
	DWORD dwLastError = 0, dwBytes_Geschrieben;
	OVERLAPPED stOverlapped = {0}; stOverlapped.Offset = dwPosition; stOverlapped.hEvent = CreateEvent(NULL, false, false, NULL);
	if(!WriteFile(hDatei, pvBuffer, dwBytes, NULL, &stOverlapped)){
		dwLastError = GetLastError();
		if(dwLastError == ERROR_IO_PENDING){
			if(GetOverlappedResult(hDatei, &stOverlapped, &dwBytes_Geschrieben, TRUE)) dwLastError = 0;
			else{ ucInfo = DB_DATEIFEHLER; dwLastError = GetLastError(); }
		}
		else ucInfo = DB_DATEIFEHLER;
	}
	CloseHandle(stOverlapped.hEvent); return dwLastError;
}
//------------------------------------------------------------------------------------------------------------------------------------------
BYTE __vectorcall COBasisServer::LeseIndex(_In_ unsigned char ucTabelle)
{
	BYTE ucReturn; HANDLE hDatei; VMBLOCK vbDatei_dpi; BYTE ucInfo;
	LARGE_INTEGER liBytes_Datei_dpi; ULONG ulBytes_Datei_dpi;  COList* vlTabelle = COListV(vmDBFelder, false);

	if(INVALID_HANDLE_VALUE != (hDatei = CreateFile(vstTabellen[ucTabelle].vbDateiName_dbi, GENERIC_READ, NULL, NULL, OPEN_EXISTING,
																									FILE_FLAG_OVERLAPPED | FILE_ATTRIBUTE_NORMAL, NULL))){
		if(GetFileSizeEx(hDatei, &liBytes_Datei_dpi)){
			ulBytes_Datei_dpi = liBytes_Datei_dpi.LowPart;
			vbDatei_dpi = VMBlock(liBytes_Datei_dpi.LowPart);
			if(!LeseDatei(hDatei, vbDatei_dpi, liBytes_Datei_dpi.LowPart, 0, ucInfo)){

				if(vstTabellen[ucTabelle].ucAttribute & AT_CRYPT){
					VMBLOCK vbDecryptText_dpi = nullptr;
					if(!DeCryptDatei(vbDatei_dpi, vbDecryptText_dpi, liBytes_Datei_dpi)){
						VMFrei(vbDatei_dpi); if(vbDecryptText_dpi) VMFrei(vbDecryptText_dpi); ucReturn = DB_CRYPTFEHLER; goto Fehler;
					}
					VMFrei(vbDatei_dpi); vbDatei_dpi = vbDecryptText_dpi;
				}
			}
			else{ ucReturn = DB_DATEIFEHLER; goto Fehler; }
		}
		else{ ucReturn = DB_DATEIFEHLER; goto Fehler; }
		CloseHandle(hDatei);
	}
	else{ ucReturn = DB_DATEIFEHLER; goto Fehler; }

	VMBLOCK vbDatei_dpd; LARGE_INTEGER liBytes_Datei_dpd, liPosition;
	if(INVALID_HANDLE_VALUE != (hDatei = CreateFile(vstTabellen[ucTabelle].vbDateiName_dbd, GENERIC_READ, NULL, NULL, OPEN_EXISTING,
																									FILE_FLAG_OVERLAPPED | FILE_ATTRIBUTE_NORMAL, NULL))){
		if(GetFileSizeEx(hDatei, &liBytes_Datei_dpd)){
			vbDatei_dpd = VMBlock(liBytes_Datei_dpd.LowPart);
			if(!LeseDatei(hDatei, vbDatei_dpd, liBytes_Datei_dpd.LowPart, 0, ucInfo)){

				if(vstTabellen[ucTabelle].ucAttribute & AT_CRYPT){
					VMBLOCK vbDecryptText_dpd = nullptr;
					if(!DeCryptDatei(vbDatei_dpd, vbDecryptText_dpd, liBytes_Datei_dpd)){
						VMFrei(vbDatei_dpd); if(vbDecryptText_dpd) VMFrei(vbDecryptText_dpd); ucReturn = DB_CRYPTFEHLER; goto Fehler;
					}
					VMFrei(vbDatei_dpd); vbDatei_dpd = vbDecryptText_dpd;
				}
			}
			else{ ucReturn = DB_DATEIFEHLER; goto Fehler; }
		}
		else{ ucReturn = DB_DATEIFEHLER; goto Fehler; }
		CloseHandle(hDatei);
	}
	else{ ucReturn = DB_DATEIFEHLER; goto Fehler; }

	InitializeCriticalSectionAndSpinCount(&vstTabellen[ucTabelle].csTabelle, DB_SpinCount);
	STDBSatz* vstDBSatz = nullptr; BYTE ucSpalte = 0; void* pvDatenSatz; void* pvVorherigerDS; ULONG ulDatenSatz = 0; char cVergleich; bool bGefunden;
	liBytes_Datei_dpi.LowPart -= BY_ULONG;
	liPosition = { 0 };

	while(liPosition.LowPart < liBytes_Datei_dpi.LowPart){
		if(!ucSpalte){
			vstDBSatz = (STDBSatz*)VMBlockS(vmDBFelder, BY_STDBSatz);
			vstDBSatz->ulNummer = ++ulDatenSatz;
			vstDBSatz->vstDBFelder = (STDBFeld*)VMBlockS(vmDBFelder, BY_STDBFeld * vstTabellen[ucTabelle].ucSpalten);
			InitializeCriticalSectionAndSpinCount(&vstDBSatz->csDatensatz, DB_SpinCount);
		}
		vstDBSatz->vstDBFelder[ucSpalte].lPosition = *(PULONG)&vbDatei_dpi[liPosition.LowPart];
		liPosition.LowPart += BY_ULONG;
		vstDBSatz->vstDBFelder[ucSpalte].stFeld.ulLange = *(PULONG)&vbDatei_dpi[liPosition.LowPart];
		vstDBSatz->vstDBFelder[ucSpalte].stFeld.ulLange -= vstDBSatz->vstDBFelder[ucSpalte].lPosition;
		if(vstTabellen[ucTabelle].vucStatusSpalten[ucSpalte] >= FT_SORTDOWN){
			vstDBSatz->vstDBFelder[ucSpalte].ucTTL = 0xFF;
			vstDBSatz->vstDBFelder[ucSpalte].stFeld.vbWert = VMBlockS(vmDBFelder, vstDBSatz->vstDBFelder[ucSpalte].stFeld.ulLange);
			MemCopy(vstDBSatz->vstDBFelder[ucSpalte].stFeld.vbWert, &vbDatei_dpd[vstDBSatz->vstDBFelder[ucSpalte].lPosition], vstDBSatz->vstDBFelder[ucSpalte].stFeld.ulLange);
		}
		else{ vstDBSatz->vstDBFelder[ucSpalte].ucTTL = 0; vstDBSatz->vstDBFelder[ucSpalte].stFeld.vbWert = nullptr; }
		if(ucSpalte < vstTabellen[ucTabelle].ucSpalten - 1) ucSpalte++;
		else{
			ucSpalte = 0; bGefunden = false;
			pvDatenSatz = vlTabelle->IteratorToBegin(); pvVorherigerDS = nullptr;
			if(!pvDatenSatz) vlTabelle->ToEndS(vstDBSatz);
			while(pvDatenSatz){
				for(BYTE ucSpalte_1 = 0; ucSpalte_1 <= vstTabellen[ucTabelle].ucLetztesSortierFeld; ucSpalte_1++){
					cVergleich = FeldVergleich(vstTabellen[ucTabelle].vucStatusSpalten[ucSpalte_1],
						((STDBSatz*)vlTabelle->Element(pvDatenSatz))->vstDBFelder[ucSpalte_1].stFeld, vstDBSatz->vstDBFelder[ucSpalte_1].stFeld);
					if(cVergleich < 0) break;
					else if(cVergleich > 0){ vlTabelle->InsertS(pvDatenSatz, pvVorherigerDS, vstDBSatz); bGefunden = true; break; }
				}
				if(bGefunden) break;
				vlTabelle->NextElement(pvDatenSatz, pvVorherigerDS);
				if(!pvDatenSatz) vlTabelle->ToEndS(vstDBSatz);
			}
		}
	}
	MemCopy(&vplLetztePositionTab[ucTabelle], &vbDatei_dpi[liPosition.LowPart], BY_ULONG);

	VMFrei(vbDatei_dpi); VMFrei(vbDatei_dpd);
	vstTabellen[ucTabelle].vlTabelle = vlTabelle;
	for(BYTE ucWurzel = 0; ucWurzel < vstTabellen[ucTabelle].ucWurzeln; ucWurzel++) BSTAusgleichen(ucTabelle, ucWurzel);
	return DB_KEINFEHLER;

Fehler:
	if(hDatei != INVALID_HANDLE_VALUE) CloseHandle(hDatei);
	return ucReturn;
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::SetzZeitAusgleichen(_In_z_ VMBLOCK vbZeit, _In_ ULONG& ulBytes)
{
	EnterCriticalSection(&csDBEngine);
	if(!ulBytes) ZeroMem(c6Ausgleichen, 6);
	else MemCopy(c6Ausgleichen, vbZeit, ulBytes);
	LeaveCriticalSection(&csDBEngine);
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::SetzZeitOptimieren(_In_z_ VMBLOCK vbZeit, _In_ ULONG& ulBytes)
{
	EnterCriticalSection(&csDBEngine);
	if(!ulBytes) ZeroMem(c6Optimieren, 6);
	else MemCopy(c6Optimieren, vbZeit, ulBytes);
	LeaveCriticalSection(&csDBEngine);
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::DBSynchron(_In_ COProtokollServer* pRePagServer)
{
	pRePagServer->NeueSendung();
	SynchronDatenBank(pRePagServer);
	if(!pRePagServer->ulBytes) pRePagServer->SendeOK();
	pRePagServer->Senden();
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::SynchronDatenBank(COProtokollServer* pRePagServer)
{
	void* pvIterator = vthlBckAusgang->ThIteratorToBegin_Lock(); ULONG ulDBAnderungenAnzahl;
	vthlBckAusgang->ThNumber(ulDBAnderungenAnzahl);
	pRePagServer->Schreibe(&ulDBAnderungenAnzahl, BY_ULONG);
	while(pvIterator){
		pRePagServer->Schreibe(vthlBckAusgang->Element(pvIterator), *((PULONG)vthlBckAusgang->Element(pvIterator)) + 5);
		vthlBckAusgang->DeleteFirstElement(pvIterator, true);
	}
	if(pRePagServer->ucInfo){
	  COStringA asEintrag = COStringAV(cDBEngine); asEintrag += "SynchronDatenBank /Fehlercode: "; 
		FehlerEintrag(pBasisServer->asName, asEintrag.c_Str(), pRePagServer->ucInfo);
	}
	vthlBckAusgang->ThIteratorEnd();
}
//------------------------------------------------------------------------------------------------------------------------------------------
bool __vectorcall COBasisServer::BenutzerGultig(COProtokollServer* pRePagServer)
{
	void* pvIterator = nullptr;
#ifndef HCORE
	pvIterator = vthlstBenutzer->ThIteratorToBegin();
	while(pvIterator){
		if(!BIT128Compare(_Benutzer->bit128Sitzung, pRePagServer->bit128Sitzung)){
			if(pRePagServer->bIPV6){
				char c46Benutzer_IPAdresse_IV6[46]; char c46Client_IPAdresse_IV6[46];
				ZeroMem(c46Benutzer_IPAdresse_IV6, 46); ZeroMem(c46Client_IPAdresse_IV6, 46);

				if(!StrCompare(InetNtop(AF_INET6, &((sockaddr_in6*)_Benutzer->stSockAdresse.vbSockaddr)->sin6_addr, c46Benutzer_IPAdresse_IV6, _Benutzer->stSockAdresse.ulLange), 46,
											 InetNtop(AF_INET6, &((sockaddr_in6*)pRePagServer->pstSockAdresse->vbSockaddr)->sin6_addr, c46Client_IPAdresse_IV6, pRePagServer->pstSockAdresse->ulLange), 46)){
					if(_Benutzer->bServer_2 != bServer_2){
						STTHClientWechsel* thstClientWechsel = (STTHClientWechsel*)VMBlock(sizeof(STTHClientWechsel));
						MemCopy(thstClientWechsel->bit128Sitzung, pRePagServer->bit128Sitzung, BY_BIT128);
						thstClientWechsel->ucProgramm = _Benutzer->ucProgramm;
						thstClientWechsel->hThread = CreateThread(NULL, 0, thClientWechsel, thstClientWechsel, CREATE_SUSPENDED, NULL);
						SetThreadPriority(thstClientWechsel->hThread, THREAD_PRIORITY_HIGHEST);
						ResumeThread(thstClientWechsel->hThread);

						_Benutzer->bServer_2 = bServer_2;
					}
					pRePagServer->ulBenutzer = _Benutzer->ulNummer;
					pRePagServer->ucRechte = _Benutzer->ucRechte;
					_Benutzer->vzLetzteAktion->Now();
					vthlstBenutzer->ThIteratorEnd(); return true;
				}
				else{ vthlstBenutzer->ThIteratorEnd(); return false; }
			}
			else{
				if(((sockaddr_in*)_Benutzer->stSockAdresse.vbSockaddr)->sin_addr.s_addr == ((sockaddr_in*)pRePagServer->pstSockAdresse->vbSockaddr)->sin_addr.s_addr){
					if(_Benutzer->bServer_2 != bServer_2){
						STTHClientWechsel* thstClientWechsel = (STTHClientWechsel*)VMBlock(sizeof(STTHClientWechsel));
						MemCopy(thstClientWechsel->bit128Sitzung, pRePagServer->bit128Sitzung, BY_BIT128);
						thstClientWechsel->ucProgramm = _Benutzer->ucProgramm;
						thstClientWechsel->hThread = CreateThread(NULL, 0, thClientWechsel, thstClientWechsel, CREATE_SUSPENDED, NULL);
						SetThreadPriority(thstClientWechsel->hThread, THREAD_PRIORITY_HIGHEST);
						ResumeThread(thstClientWechsel->hThread);

						_Benutzer->bServer_2 = bServer_2;
					}
					pRePagServer->ulBenutzer = _Benutzer->ulNummer;
					pRePagServer->ucRechte = _Benutzer->ucRechte;
					_Benutzer->vzLetzteAktion->Now();
					vthlstBenutzer->ThIteratorEnd(); return true;
				}
				else{ vthlstBenutzer->ThIteratorEnd(); return false; }
			}
		}
		vthlstBenutzer->NextElement(pvIterator);
	}
	vthlstBenutzer->ThIteratorEnd(); return false;

	return false;
#else
	pvIterator = vthlstCore->ThIteratorToBegin();
	while(pvIterator){
		if(!BIT128Compare(_Core->bit128Sitzung, pRePagServer->bit128Sitzung)){
			if(pRePagServer->bIPV6){
				char c46Benutzer_IPAdresse_IV6[46];  char c46Client_IPAdresse_IV6[46];
				ZeroMem(c46Benutzer_IPAdresse_IV6, 46); ZeroMem(c46Client_IPAdresse_IV6, 46);

				if(!StrCompare(inet_ntop(AF_INET6, &((sockaddr_in6*)_Core->stSockAdresse.vbSockaddr)->sin6_addr, c46Benutzer_IPAdresse_IV6, 46), 46,
											 inet_ntop(AF_INET6, &((sockaddr_in6*)pRePagServer->pstSockAdresse->vbSockaddr)->sin6_addr, c46Client_IPAdresse_IV6, 46), 46)){
					pRePagServer->ucRechte = _Core->ucRechte;
					pRePagServer->ulBenutzer = PR_CORE;
					_Core->vzLetzteAktion->Now();
					pRePagServer->ap16AES_CryptKeys = _Core->av16AES_CryptKeys;
					vthlstCore->ThIteratorEnd(); return true;
				}
				else{ vthlstCore->ThIteratorEnd(); return false; }
			}
			else{
				if(((sockaddr_in*)_Core->stSockAdresse.vbSockaddr)->sin_addr.s_addr == ((sockaddr_in*)pRePagServer->pstSockAdresse->vbSockaddr)->sin_addr.s_addr){
					pRePagServer->ucRechte = _Core->ucRechte;
					pRePagServer->ulBenutzer = PR_CORE;
					_Core->vzLetzteAktion->Now();
					pRePagServer->ap16AES_CryptKeys = _Core->av16AES_CryptKeys;
					vthlstCore->ThIteratorEnd(); return true;
				}
				else{ vthlstCore->ThIteratorEnd(); return false; }
			}
		}
		vthlstCore->NextElement(pvIterator);
	}
	vthlstCore->ThIteratorEnd(); return false;
#endif
}
//------------------------------------------------------------------------------------------------------------------------------------------
bool __vectorcall COBasisServer::RechteKontrolle(COProtokollServer* pRePagServer, unsigned char ucRechte)
{
	char c2Rechte[2]; WSABUF wsaBuffer; wsaBuffer.buf = c2Rechte; wsaBuffer.len = 2;
	if(pRePagServer->ucRechte & ucRechte){
		*(PUSHORT)&c2Rechte = 0;
		WSASenden_Overlapped(pRePagServer, wsaBuffer);
		return true;
	}
 else{
	 c2Rechte[0] = -1; c2Rechte[1] = SF_KEINRECHT; 
	 WSASenden_Overlapped(pRePagServer, wsaBuffer);
	 shutdown(pRePagServer->scSocket, SD_SEND);
 }
 return false;
}
//------------------------------------------------------------------------------------------------------------------------------------------
DWORD __vectorcall COBasisServer::WSASenden_Overlapped(COProtokollServer* pRePagServer, WSABUF& wsaBuffer)
{
	DWORD dwWSALastError = 0, dwBytes_Transfer = 0, dwFlags = 0;
	WSAOVERLAPPED stWSAOverlapped = { 0 }; stWSAOverlapped.hEvent = WSACreateEvent();
	if(WSASend(pRePagServer->scSocket, &wsaBuffer, 1, &dwBytes_Transfer, dwFlags, &stWSAOverlapped, NULL)){
		dwWSALastError = WSAGetLastError();
		if(dwWSALastError == WSA_IO_PENDING){
			if(!WSAWaitForMultipleEvents(1, &stWSAOverlapped.hEvent, FALSE, INFINITE, FALSE)){
				WSAResetEvent(stWSAOverlapped.hEvent);
				if(WSAGetOverlappedResult(pRePagServer->scSocket, &stWSAOverlapped, &dwBytes_Transfer, FALSE, &dwFlags)) dwWSALastError = 0;
				else dwWSALastError = WSAGetLastError();
			}
			else dwWSALastError = WSAGetLastError();
		}
	}
	WSACloseEvent(stWSAOverlapped.hEvent);
	return dwWSALastError;
}
//------------------------------------------------------------------------------------------------------------------------------------------
DWORD __vectorcall COBasisServer::WSAEmpfangen_Overlapped(COProtokollServer* pRePagServer, WSABUF& wsaBuffer)
{
	DWORD dwWSALastError = 0, dwBytes_Transfer = 0, dwFlags = 0;
	WSAOVERLAPPED stWSAOverlapped = { 0 }; stWSAOverlapped.hEvent = WSACreateEvent();
	if(WSARecv(pRePagServer->scSocket, &wsaBuffer, 1, &dwBytes_Transfer, &dwFlags, &stWSAOverlapped, NULL)){
		dwWSALastError = WSAGetLastError();
		if(dwWSALastError == WSA_IO_PENDING){
			if(!WSAWaitForMultipleEvents(1, &stWSAOverlapped.hEvent, FALSE, INFINITE, FALSE)){
				WSAResetEvent(stWSAOverlapped.hEvent);
				if(WSAGetOverlappedResult(pRePagServer->scSocket, &stWSAOverlapped, &dwBytes_Transfer, FALSE, &dwFlags))	dwWSALastError = 0;
				else dwWSALastError = WSAGetLastError();
			}
			else dwWSALastError = WSAGetLastError();
		}
	}
	wsaBuffer.len = dwBytes_Transfer;
	WSACloseEvent(stWSAOverlapped.hEvent);
	return dwWSALastError;
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::BenutzerAnmeldung(COProtokollServer* pRePagServer)
{
	if(pRePagServer->Empfangen()){
		STBenutzer* vstBenutzer = (STBenutzer*)VMBlock(vmServer, sizeof(STBenutzer));
		vstBenutzer->vzLetzteAktion = COTimeV(vmServer);
		vstBenutzer->vzAnmeldung = COTimeV(vmServer);
		pRePagServer->LeseZeit(vstBenutzer->vzAnmeldung);
		pRePagServer->Lese(&vstBenutzer->bit128Sitzung, BY_BIT128);
		pRePagServer->Lese(&vstBenutzer->stSockAdresse.ulLange, BY_ULONG);
		vstBenutzer->stSockAdresse.vbSockaddr = VMBlock(vmServer, vstBenutzer->stSockAdresse.ulLange);
		pRePagServer->Lese(vstBenutzer->stSockAdresse.vbSockaddr, vstBenutzer->stSockAdresse.ulLange);
		pRePagServer->Lese(&vstBenutzer->ulNummer, BY_ULONG);
		pRePagServer->Lese(&vstBenutzer->ucProgramm, BY_BYTE);
		pRePagServer->Lese(&vstBenutzer->ucRechte, BY_BYTE);
		vstBenutzer->bServer_2 = bServer_2;

		if(!pRePagServer->ucInfo){
			vstBenutzer->vzLetzteAktion->Now();

			vthlstBenutzer->ThToEnd(vstBenutzer);
			if(BDoppel){
				STTHServer2Anmeldung* thstServer2Anmeldung = (STTHServer2Anmeldung*)VMBlock(sizeof(STTHServer2Anmeldung));
				MemCopy(thstServer2Anmeldung->bit128Sitzung, vstBenutzer->bit128Sitzung, BY_BIT128);
				thstServer2Anmeldung->hThread = CreateThread(NULL, 0, thServer2Anmeldung, thstServer2Anmeldung, CREATE_SUSPENDED, NULL);
				SetThreadPriority(thstServer2Anmeldung->hThread, THREAD_PRIORITY_ABOVE_NORMAL);
				ResumeThread(thstServer2Anmeldung->hThread);
			}

			pRePagServer->SendeOK();
		}
	}
	pRePagServer->Senden();
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::BenutzerAbmeldung(COProtokollServer* pRePagServer)
{
 if(pRePagServer->Empfangen()){ BIT128 bit128Sitzung;
	 pRePagServer->Lese(bit128Sitzung, BY_BIT128); 

	void* pvIterator = vthlstBenutzer->ThIteratorToBegin_Lock(); void* pvLoschen = nullptr;
		while(pvIterator){
			if(!BIT128Compare(_Benutzer->bit128Sitzung, bit128Sitzung)){
				if(BDoppel){
					STTHServer2Abmeldung* thstServer2Abmeldung = (STTHServer2Abmeldung*)VMBlock(sizeof(STTHServer2Abmeldung));
					MemCopy(thstServer2Abmeldung->bit128Sitzung, bit128Sitzung, BY_BIT128);
					thstServer2Abmeldung->ulBenutzer = _Benutzer->ulNummer;
					thstServer2Abmeldung->ucProgramm = _Benutzer->ucProgramm;
					thstServer2Abmeldung->hThread = CreateThread(NULL, 0, thServer2Abmeldung, thstServer2Abmeldung, CREATE_SUSPENDED, NULL);
					SetThreadPriority(thstServer2Abmeldung->hThread, THREAD_PRIORITY_LOWEST);
					ResumeThread(thstServer2Abmeldung->hThread);
				}

				VMFrei(vmServer, _Benutzer->stSockAdresse.vbSockaddr); VMFreiV(_Benutzer->vzAnmeldung); VMFreiV(_Benutzer->vzLetzteAktion);
				vthlstBenutzer->DeleteElement(pvIterator, pvLoschen, true);
				break;
			}
			vthlstBenutzer->NextElement(pvIterator, pvLoschen);
		}
		vthlstBenutzer->ThIteratorEnd();

		pRePagServer->SendeOK();
 }
 pRePagServer->Senden();
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::Sitzungsliste(COProtokollServer* pRePagServer)
{
	pRePagServer->NeueSendung();
	void* pvIterator = vthlstBenutzer->ThIteratorToBegin();
	while(pvIterator){
			pRePagServer->Schreibe(&_Benutzer->bit128Sitzung, BY_BIT128);
			pRePagServer->SchreibeZeit(_Benutzer->vzAnmeldung);
			pRePagServer->SchreibeZeit(_Benutzer->vzLetzteAktion);
			pRePagServer->Schreibe(&_Benutzer->stSockAdresse.ulLange, BY_ULONG);
			pRePagServer->Schreibe(_Benutzer->stSockAdresse.vbSockaddr, _Benutzer->stSockAdresse.ulLange);
			pRePagServer->Schreibe(&_Benutzer->ulNummer, BY_ULONG);
			pRePagServer->Schreibe(&_Benutzer->ucProgramm, BY_BYTE);
			pRePagServer->Schreibe(&_Benutzer->ucRechte, BY_BYTE);
			pRePagServer->Schreibe(&_Benutzer->bServer_2, BY_BYTE);
			vthlstBenutzer->NextElement(pvIterator);
	}
	vthlstBenutzer->ThIteratorEnd();
	pRePagServer->Senden();
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::Server2Anmeldung(COProtokollServer* pRePagServer)
{
#ifndef HCORE
	if(pRePagServer->Empfangen()){
		STBenutzer *vstBenutzer = (STBenutzer*)VMBlock(vmServer, sizeof(STBenutzer));
		vstBenutzer->vzLetzteAktion = COTimeV(vmServer);
		vstBenutzer->vzAnmeldung = COTimeV(vmServer);
		pRePagServer->Lese(&vstBenutzer->bit128Sitzung, BY_BIT128);
		pRePagServer->LeseZeit(vstBenutzer->vzAnmeldung);
		pRePagServer->LeseZeit(vstBenutzer->vzLetzteAktion);
		pRePagServer->Lese(&vstBenutzer->stSockAdresse.ulLange, BY_ULONG);
		vstBenutzer->stSockAdresse.vbSockaddr = VMBlock(vmServer, vstBenutzer->stSockAdresse.ulLange);
		pRePagServer->Lese(vstBenutzer->stSockAdresse.vbSockaddr, vstBenutzer->stSockAdresse.ulLange);
		pRePagServer->Lese(&vstBenutzer->ulNummer, BY_LONG);
		pRePagServer->Lese(&vstBenutzer->ucProgramm, BY_BYTE);
		pRePagServer->Lese(&vstBenutzer->ucRechte, BY_BYTE);
		pRePagServer->Lese(&vstBenutzer->bServer_2, BY_BYTE);

		if(!pRePagServer->ucInfo){
			vthlstBenutzer->ThToEnd(vstBenutzer);
			pRePagServer->SendeOK();
		}
	}
	pRePagServer->Senden();
#endif
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::Server2Abmeldung(COProtokollServer* pRePagServer)
{
 if(pRePagServer->Empfangen()){ BIT128 bit128Sitzung;
	 pRePagServer->Lese(bit128Sitzung, BY_BIT128);

	 void* pvIterator = vthlstBenutzer->ThIteratorToBegin_Lock(); void* pvLoschen = nullptr;
		while(pvIterator){
			if(!BIT128Compare(_Benutzer->bit128Sitzung, bit128Sitzung)){
				VMFrei(vmServer, _Benutzer->stSockAdresse.vbSockaddr); VMFreiV(_Benutzer->vzAnmeldung); VMFreiV(_Benutzer->vzLetzteAktion);
				vthlstBenutzer->DeleteElement(pvIterator, pvLoschen, true);
				break;
			}
			vthlstBenutzer->NextElement(pvIterator, pvLoschen);
		}
		vthlstBenutzer->ThIteratorEnd();

		pRePagServer->SendeOK();
 }
 pRePagServer->Senden();
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::ClientWechsel(COProtokollServer* pRePagServer)
{
 if(pRePagServer->Empfangen()){ BIT128 bit128Sitzung;
	 pRePagServer->Lese(bit128Sitzung, BY_BIT128);

	void* pvIterator = vthlstBenutzer->ThIteratorToBegin_Lock();
		while(pvIterator){
			if(!BIT128Compare(_Benutzer->bit128Sitzung, bit128Sitzung)){
					if(bServer_2) _Benutzer->bServer_2 = false;
					else _Benutzer->bServer_2 = true;
					char c37Zahl[37]; COStringA asEintrag("Clientwechsel-Sitzung: "); asEintrag += BIT128toGUID(c37Zahl, bit128Sitzung);
					asEintrag += " /Programm: "; asEintrag += ULONGtoCHAR(c37Zahl, _Benutzer->ucProgramm); FehlerEintrag(pBasisServer->asName, asEintrag.c_Str(), pRePagServer->ucInfo);
					break;
			}
			vthlstBenutzer->NextElement(pvIterator);
		}
		vthlstBenutzer->ThIteratorEnd();
		pRePagServer->SendeOK();
 }
 pRePagServer->Senden();
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::Sitzungen(COProtokollServer* pRePagServer)
{
	char c46IPBuffer[46]; ZeroMem(c46IPBuffer, 46); COStringA asIPNummer;
	pRePagServer->NeueSendung();
	void* pvIterator = vthlstBenutzer->ThIteratorToBegin();
	while(pvIterator){
		pRePagServer->Schreibe(&_Benutzer->bit128Sitzung, BY_BIT128);
		pRePagServer->Schreibe(&_Benutzer->ulNummer, BY_ULONG);
		pRePagServer->Schreibe(&_Benutzer->ucProgramm, BY_BYTE);
		pRePagServer->Schreibe(&_Benutzer->ucRechte, BY_BYTE);
		pRePagServer->SchreibeZeit(_Benutzer->vzAnmeldung);
		pRePagServer->SchreibeZeit(_Benutzer->vzLetzteAktion);
		if(!pRePagServer->bIPV6) asIPNummer = inet_ntop(AF_INET, &((sockaddr_in*)_Benutzer->stSockAdresse.vbSockaddr)->sin_addr, c46IPBuffer, 16);
		else asIPNummer = inet_ntop(AF_INET6, &((sockaddr_in6*)_Benutzer->stSockAdresse.vbSockaddr)->sin6_addr, c46IPBuffer, 46);
		pRePagServer->SchreibeStringA(&asIPNummer, FT_SHORTSTR);
		pRePagServer->Schreibe(&_Benutzer->bServer_2, BY_BYTE);  
		vthlstBenutzer->NextElement(pvIterator);
	}
	if(!pRePagServer->ulBytes) pRePagServer->ucInfo = 1;
	vthlstBenutzer->ThIteratorEnd();
	pRePagServer->Senden();
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::VirtualMemory(COProtokollServer* pRePagServer)
{
 if(pRePagServer->Empfangen()){ char cSpeicher; ULONG ulSeite;
	 pRePagServer->Lese(&cSpeicher, BY_CHAR);
	 pRePagServer->Lese(&ulSeite, BY_ULONG);
	 pRePagServer->NeueSendung();

	 VMBLOCK vbBelegung;
		switch(cSpeicher){
				case 0  : VMOccupancy("Standard", vbBelegung); break;
				case 1  : VMOccupancyPage("Database", vbBelegung); break;
				case 2  : VMOccupancy("Server", vbBelegung); break;
				default : VMOccupancy("Protocol", vbBelegung); break;
		}
		ULONG ulBytes_Belegung = StrLength(vbBelegung);
		pRePagServer->Schreibe(&ulBytes_Belegung, BY_ULONG); 
		pRePagServer->Schreibe(vbBelegung, ulBytes_Belegung); VMFrei(vbBelegung);
 }
 pRePagServer->Senden();
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::CoreConnect(COProtokollServer* pRePagServer)
{
	if(pRePagServer->Empfangen()){
		BYTE ucServer;
		pRePagServer->Lese(&ucServer, BY_BYTE);
		pRePagServer->NeueSendung();

		BYTE ucVersuche = 2; COProtokollClient* vRePagClient;
		do{
			vRePagClient = COProtokollClientV(vmProtokoll, &stCoreServer, NULL);

			vRePagClient->Schreibe(&ucServer, BY_BYTE);

			if(vRePagClient->SendeAufgabe_Server_2(CS_CORECONNECT, CS_VINTERN)){
				if(vRePagClient->Senden()){
					if(vRePagClient->Empfangen() == BY_BYTE){
						if(!vRePagClient->ucInfo) vRePagClient->Lese(&pRePagServer->ucInfo, BY_BYTE);
					}
					else{ 
						ULONG ulBytes = vRePagClient->ulBytes;
						VMBLOCK vbTemp = VMBlock(ulBytes);
						vRePagClient->Lese(vbTemp, ulBytes);
						pRePagServer->Schreibe(vbTemp, ulBytes);					
						VMFrei(vbTemp);
					}
				}
			}

			if(vRePagClient->ucInfo){
				if(!--ucVersuche){
					pRePagServer->ucInfo = 1; FehlerEintrag(pBasisServer->asName, "CoreConnect - Fehler bei Verbindung zu Server", pRePagServer->ucInfo);
				}
			}
			else ucVersuche = 0;
			VMFreiV(vRePagClient);
		} while(ucVersuche);
	}
	pRePagServer->Senden();
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::CoreMemory(COProtokollServer* pRePagServer)
{
	if(pRePagServer->Empfangen()){
		BYTE ucSpeicher; ULONG ulSeite;
		pRePagServer->Lese(&ucSpeicher, BY_BYTE);
		pRePagServer->Lese(&ulSeite, BY_ULONG);
		pRePagServer->NeueSendung();

		BYTE ucVersuche = 2; COProtokollClient* vRePagClient;
		do{
			vRePagClient = COProtokollClientV(vmProtokoll, &stCoreServer, NULL);

			vRePagClient->Schreibe(&ucSpeicher, BY_BYTE);
			vRePagClient->Schreibe(&ulSeite, BY_ULONG);

			if(vRePagClient->SendeAufgabe_Server_2(CS_COREMEMORY, CS_VINTERN)){
				if(vRePagClient->Senden()){
					if(vRePagClient->Empfangen() == BY_BYTE){
						if(!vRePagClient->ucInfo) vRePagClient->Lese(&pRePagServer->ucInfo, BY_BYTE);
					}
					else{
						ULONG ulBytes = vRePagClient->ulBytes;
						VMBLOCK vbTemp = VMBlock(ulBytes);
						vRePagClient->Lese(vbTemp, ulBytes);
						pRePagServer->Schreibe(vbTemp, ulBytes);
						VMFrei(vbTemp);
					}
				}
			}

			if(vRePagClient->ucInfo){
				if(!--ucVersuche){
					pRePagServer->ucInfo = 1; FehlerEintrag(pBasisServer->asName, "CoreMemory - Fehler bei Verbindung zu Server", pRePagServer->ucInfo);
				}
			}
			else ucVersuche = 0;
			VMFreiV(vRePagClient);
		}
		while(ucVersuche);
	}
	pRePagServer->Senden();
}
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COBasisServer::DBEncryptInital(COProtokollServer* pRePagServer)
{
	HANDLE hDatei; LARGE_INTEGER liBytes_dbd, liBytes_dbi; VMBLOCK vbChipperText = nullptr; VMBLOCK vbDatei_dbd, vbDatei_dbi; BYTE ucTabelle;
	if(pRePagServer->Empfangen()){
		pRePagServer->Lese(&ucTabelle, BY_BYTE);
		pRePagServer->Lese(&liBytes_dbd.LowPart, BY_ULONG);
		vbDatei_dbd = VMBlock(liBytes_dbd.LowPart);	pRePagServer->Lese(vbDatei_dbd, liBytes_dbd.LowPart);
		pRePagServer->Lese(&liBytes_dbi.LowPart, BY_ULONG);
		vbDatei_dbi = VMBlock(liBytes_dbi.LowPart);	pRePagServer->Lese(vbDatei_dbi, liBytes_dbi.LowPart);
		pRePagServer->NeueSendung();

		if(INVALID_HANDLE_VALUE != (hDatei = CreateFile(vstTabellen[ucTabelle].vbDateiName_dbd, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING,
																										FILE_FLAG_OVERLAPPED | FILE_ATTRIBUTE_ARCHIVE | FILE_FLAG_WRITE_THROUGH, NULL))){
			if(!EnCryptDatei(vbDatei_dbd, vbChipperText, liBytes_dbd)) pRePagServer->ucInfo = 1;
			else{ if(SchreibeDatei(hDatei, vbChipperText, liBytes_dbd.LowPart, 0, pRePagServer->ucInfo)) pRePagServer->ucInfo = 2; }
			CloseHandle(hDatei); VMFrei(vbChipperText);
		}
		else pRePagServer->ucInfo = 3;

		if(pRePagServer->ucInfo){ pRePagServer->Senden(); return; }

		if(INVALID_HANDLE_VALUE != (hDatei = CreateFile(vstTabellen[ucTabelle].vbDateiName_dbi, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING,
																										FILE_FLAG_OVERLAPPED | FILE_ATTRIBUTE_ARCHIVE | FILE_FLAG_WRITE_THROUGH, NULL))){
			if(!EnCryptDatei(vbDatei_dbi, vbChipperText, liBytes_dbi)) pRePagServer->ucInfo = 4;
			else{ if(SchreibeDatei(hDatei, vbChipperText, liBytes_dbi.LowPart, 0, pRePagServer->ucInfo)) pRePagServer->ucInfo = 5; }
			CloseHandle(hDatei); VMFrei(vbChipperText);
		}
		else pRePagServer->ucInfo = 6;

		if(!pRePagServer->ucInfo){ LeseIndex(ucTabelle); pRePagServer->SendeOK(); }

		VMFrei(vbDatei_dbd); VMFrei(vbDatei_dbi);
	}
	pRePagServer->Senden();
}