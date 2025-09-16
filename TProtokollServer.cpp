/******************************************************************************
MIT License

Copyright(c) 2025 René Pagel

Filename: TProtokollServer.cpp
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
#include "TProtokollServer.h"
#pragma warning(disable : 4996)
//-------------------------------------------------------------------------------------------------------------------------------------------
#define _Aufgabe *(PUSHORT)&c40Aufgabe[18]
#define _Version *(PUSHORT)&c40Aufgabe[0]

char cUnbekannt[] = "RePag.net";
//-------------------------------------------------------------------------------------------------------------------------------------------
DWORD WINAPI thEintragServer(void* pvParam)
{
#ifndef HCORE
	BYTE ucVersuche = 2; COProtokollClient* vRePagClient; COTime zZeit; 
	do{ 
		vRePagClient = COProtokollClientV(vmProtokoll, &pBasisServer->stAdminServer, 0);

		zZeit.Now();
		vRePagClient->SchreibeZeit(&zZeit);
		vRePagClient->SchreibeStringA(&((STTHEintragServer*)pvParam)->asServerName, FT_SHORTSTR);
		vRePagClient->SchreibeStringA(&((STTHEintragServer*)pvParam)->asEintrag, FT_SHORTSTR);

		if(vRePagClient->SendeAufgabe(CS_EINTRAGPROTOKOLL, CS_VINTERN)){
			if(vRePagClient->Senden()){
				if(vRePagClient->Empfangen()){
					if(!vRePagClient->ucInfo) vRePagClient->Lese(&vRePagClient->ucInfo, BY_BYTE);
				}
			}
		}

		if(vRePagClient->ucInfo) ucVersuche--;
		else ucVersuche = 0; 
		VMFreiV(vRePagClient);
	}
	while(ucVersuche);

	HANDLE hThread = ((STTHEintragServer*)pvParam)->hThread;
	VMFrei(pvParam);
	CloseHandle(hThread);
#endif
	return NULL;
}
//-------------------------------------------------------------------------------------------------------------------------------------------
DWORD WINAPI thServer2Anmeldung(void* pvParam)
{
#ifndef HCORE
	BYTE ucVersuche = 2; COProtokollClient* vRePagClient; BYTE ucProgramm; ULONG ulBenutzer; void* pvIterator; bool bAbbruch = false;
	do{
		vRePagClient = COProtokollClientV(vmProtokoll, &pBasisServer->stServer, 0);

			pvIterator = vthlstBenutzer->ThIteratorToBegin();
			while(pvIterator){
				if(!BIT128Compare(((STBenutzer*)vthlstBenutzer->Element(pvIterator))->bit128Sitzung, ((STTHServer2Anmeldung*)pvParam)->bit128Sitzung)){
					vRePagClient->Schreibe(&((STBenutzer*)vthlstBenutzer->Element(pvIterator))->bit128Sitzung, BY_BIT128);
					vRePagClient->SchreibeZeit(((STBenutzer*)vthlstBenutzer->Element(pvIterator))->vzAnmeldung);
					vRePagClient->SchreibeZeit(((STBenutzer*)vthlstBenutzer->Element(pvIterator))->vzLetzteAktion);
					vRePagClient->Schreibe(&((STBenutzer*)vthlstBenutzer->Element(pvIterator))->stSockAdresse.ulLange, BY_ULONG);
					vRePagClient->Schreibe(((STBenutzer*)vthlstBenutzer->Element(pvIterator))->stSockAdresse.vbSockaddr, ((STBenutzer*)vthlstBenutzer->Element(pvIterator))->stSockAdresse.ulLange);
					vRePagClient->Schreibe(&((STBenutzer*)vthlstBenutzer->Element(pvIterator))->ulNummer, BY_ULONG);
					vRePagClient->Schreibe(&((STBenutzer*)vthlstBenutzer->Element(pvIterator))->ucProgramm, BY_BYTE);
					vRePagClient->Schreibe(&((STBenutzer*)vthlstBenutzer->Element(pvIterator))->ucRechte, BY_BYTE);
					vRePagClient->Schreibe(&((STBenutzer*)vthlstBenutzer->Element(pvIterator))->bServer_2, BY_BOOL);

					ulBenutzer = ((STBenutzer*)vthlstBenutzer->Element(pvIterator))->ulNummer;
					ucProgramm = ((STBenutzer*)vthlstBenutzer->Element(pvIterator))->ucProgramm;
					break;
				}
				vthlstBenutzer->NextElement(pvIterator);
			}
			vthlstBenutzer->ThIteratorEnd();

			if(bAbbruch) ucVersuche = 0; 
			else{
				bool bSendeAufgabe;
				if(!pBasisServer->bServer_2) bSendeAufgabe = vRePagClient->SendeAufgabe_Server_1(CS_SERVER2ANMELDUNG, CS_VINTERN);
				else bSendeAufgabe = vRePagClient->SendeAufgabe_Server_2(CS_SERVER2ANMELDUNG, CS_VINTERN);

				if(bSendeAufgabe){
					if(vRePagClient->Senden()){
						if(vRePagClient->Empfangen()){
							if(!vRePagClient->ucInfo) vRePagClient->Lese(&vRePagClient->ucInfo, BY_BYTE);
						}
					}
				}

				if(vRePagClient->ucInfo){
					if(!--ucVersuche && vRePagClient->ucInfo > PF_KEINEVERBINDUNG){ char c11Zahl[11]; COStringA asEintrag("Server2Anmeldung - Fehler bei Verbindung Benutzer: ");
						asEintrag += ULONGtoCHAR(c11Zahl, ulBenutzer); asEintrag += " /Programm: "; asEintrag += ULONGtoCHAR(c11Zahl, ucProgramm); asEintrag += " /Fehlercode: "; 
						asEintrag += ULONGtoCHAR(c11Zahl, vRePagClient->ucInfo); frLogEintrag_Client(vRePagClient, &pBasisServer->stAdminServer, asEintrag.c_Str()); }
				}
				else ucVersuche = 0;    
			}
			VMFreiV(vRePagClient);
	}
	while(ucVersuche);

	HANDLE hThread = ((STTHServer2Anmeldung*)pvParam)->hThread;
	VMFrei(pvParam);
	CloseHandle(hThread);
#endif
	return NULL;
}
//-------------------------------------------------------------------------------------------------------------------------------------------
DWORD WINAPI thServer2Abmeldung(void* pvParam)
{
#ifndef HCORE
	BYTE ucVersuche = 2; COProtokollClient* vRePagClient;
	do{ 
		vRePagClient = COProtokollClientV(vmProtokoll, &pBasisServer->stServer, 0);

		vRePagClient->Schreibe(&((STTHServer2Abmeldung*)pvParam)->bit128Sitzung, BY_BIT128);

		bool bSendeAufgabe;
		if(!pBasisServer->bServer_2) bSendeAufgabe = vRePagClient->SendeAufgabe_Server_1(CS_SERVER2ABMELDUNG, CS_VINTERN);
		else bSendeAufgabe = vRePagClient->SendeAufgabe_Server_2(CS_SERVER2ABMELDUNG, CS_VINTERN);

			if(bSendeAufgabe){
				if(vRePagClient->Senden()){
					if(vRePagClient->Empfangen()){
						if(!vRePagClient->ucInfo) vRePagClient->Lese(&vRePagClient->ucInfo, BY_BYTE);
					}
				}
			}

		if(vRePagClient->ucInfo){
			if(!--ucVersuche && vRePagClient->ucInfo > PF_KEINEVERBINDUNG){ char c11Zahl[11]; COStringA asEintrag("Server2Abmeldung - Fehler bei Verbindung Benutzer: ");
				asEintrag += ULONGtoCHAR(c11Zahl, ((STTHServer2Abmeldung*)pvParam)->ulBenutzer);
				asEintrag += " /Programm: "; asEintrag += ULONGtoCHAR(c11Zahl, ((STTHServer2Abmeldung*)pvParam)->ucProgramm);
				asEintrag += " /Fehlercode: "; asEintrag += ULONGtoCHAR(c11Zahl, vRePagClient->ucInfo); frLogEintrag_Client(vRePagClient, &pBasisServer->stAdminServer, asEintrag.c_Str()); }
		}
		else ucVersuche = 0;
		VMFreiV(vRePagClient);
	}
	while(ucVersuche);

	HANDLE hThread = ((STTHServer2Abmeldung*)pvParam)->hThread;
	VMFrei(pvParam);
	CloseHandle(hThread);
#endif
	return NULL;
}
//-------------------------------------------------------------------------------------------------------------------------------------------
DWORD WINAPI thClientWechsel(void* pvParam)
{
	BYTE ucVersuche  = 2; COProtokollClient* vRePagClient;
	do{
		vRePagClient = COProtokollClientV(vmProtokoll, &pBasisServer->stServer, 0);

			vRePagClient->Schreibe(&((STTHClientWechsel*)pvParam)->bit128Sitzung, BY_BIT128);

			bool bSendeAufgabe;
			if(!pBasisServer->bServer_2) bSendeAufgabe = vRePagClient->SendeAufgabe_Server_1(CS_CLIENTWECHSEL, CS_VINTERN);
			else bSendeAufgabe = vRePagClient->SendeAufgabe_Server_2(CS_CLIENTWECHSEL, CS_VINTERN);

			if(bSendeAufgabe){
				if(vRePagClient->Senden()){
					if(vRePagClient->Empfangen()){
						if(!vRePagClient->ucInfo) vRePagClient->Lese(&vRePagClient->ucInfo, BY_BYTE);
					}
				}
			}

			if(vRePagClient->ucInfo) ucVersuche--;
			else ucVersuche = 0;
			VMFreiV(vRePagClient);
	}
	while(ucVersuche);

	HANDLE hThread = ((STTHClientWechsel*)pvParam)->hThread;
	VMFrei(pvParam);
	CloseHandle(hThread);
	return NULL;
}
//-------------------------------------------------------------------------------------------------------------------------------------------
DWORD WINAPI thExternSystemAbmeldung(void* pvParam)
{
#ifndef HCORE
	BYTE ucVersuche = 2; COProtokollClient* vRePagClient;
	do{ 
		vRePagClient = COProtokollClientV(vmProtokoll, &pBasisServer->stLoginServer, 0);

		vRePagClient->Schreibe(((STTHExternSystemAbmeldung*)pvParam)->cstLogout, ((STTHExternSystemAbmeldung*)pvParam)->ulGrosse);

		if(vRePagClient->SendeAufgabe(CS_EXTERNSYSTEMABMELDUNG, CS_VINTERN)){
			if(vRePagClient->Senden()){
				if(vRePagClient->Empfangen()) vRePagClient->Lese(&vRePagClient->ucInfo, BY_BYTE);
			}
		}

		if(vRePagClient->ucInfo){	ucVersuche--;
			if(!ucVersuche && vRePagClient->ucInfo > PF_KEINEVERBINDUNG){ COStringA asEintrag("ExterneAbmeldung - Fehler bei Verbindung /Fehlercode: ");
				FehlerEintrag(pBasisServer->asName, asEintrag.c_Str(), vRePagClient->ucInfo); }
		}
		else ucVersuche = 0;
		VMFreiV(vRePagClient);
	}
	while(ucVersuche);

	VMFrei(((STTHExternSystemAbmeldung*)pvParam)->cstLogout);

	HANDLE hThread = ((STTHExternSystemAbmeldung*)pvParam)->hThread;
	VMFrei(pvParam);
	CloseHandle(hThread);
#endif
	return NULL;
}
//-------------------------------------------------------------------------------------------------------------------------------------------
DWORD WINAPI thServerSocket_IV4(void* pvParam)
{
	SOCKET srvListenSocket = WSASocket(AF_INET, SOCK_STREAM, IPPROTO_TCP, NULL, 0, WSA_FLAG_OVERLAPPED);
	if(srvListenSocket == INVALID_SOCKET){ CloseHandle(((STTHServerSocket_IV4*)pvParam)->hThread); VMFrei(vmServer, pvParam); return 1; }

	STSockAdresse* pstSockAdresse;
	if(!pBasisServer->bServer_2) pstSockAdresse = &pBasisServer->stServer.stSockaddrIV4_1;
	else pstSockAdresse = &pBasisServer->stServer.stSockaddrIV4_2;

	if(bind(srvListenSocket, (SOCKADDR*)pstSockAdresse->vbSockaddr, pstSockAdresse->ulLange) == SOCKET_ERROR){
		closesocket(srvListenSocket); CloseHandle(((STTHServerSocket_IV4*)pvParam)->hThread); VMFrei(vmServer, pvParam); return 1; }

	int iBuffer_Snd = SV_SENDRECVBUFFER * 10; int iBuffer_Rcv = SV_SENDRECVBUFFER * 100;
	int iKeepAlive = 128; LINGER lingerWarten; lingerWarten.l_onoff = TRUE; lingerWarten.l_linger = CS_LINGERWARTEN; int iTimeOut = 10000;
	setsockopt(srvListenSocket, SOL_SOCKET, SO_RCVBUF, (char*)&iBuffer_Rcv, BY_LONG);
	setsockopt(srvListenSocket, SOL_SOCKET, SO_SNDBUF, (char*)&iBuffer_Snd, BY_LONG);
	setsockopt(srvListenSocket, SOL_SOCKET, SO_KEEPALIVE, (char*)&iKeepAlive, BY_LONG);
	setsockopt(srvListenSocket, SOL_SOCKET, SO_LINGER, (char*)&lingerWarten, BY_ULONG);
	setsockopt(srvListenSocket, SOL_SOCKET, SO_SNDTIMEO, (char*)&iTimeOut, BY_INT);
	setsockopt(srvListenSocket, SOL_SOCKET, SO_RCVTIMEO, (char*)&iTimeOut, BY_INT);

	if(listen(srvListenSocket, SOMAXCONN) == SOCKET_ERROR){
		closesocket(srvListenSocket); CloseHandle(((STTHServerSocket_IV4*)pvParam)->hThread); VMFrei(vmServer, pvParam); return 1; }

	SOCKET srvAcceptSocket; sockaddr srvSockaddr = { 0 }; int iBytes_Sockaddr = sizeof(sockaddr);
	while(TRUE){ 
		srvAcceptSocket = SOCKET_ERROR;
		while(srvAcceptSocket == SOCKET_ERROR){ srvAcceptSocket = WSAAccept(srvListenSocket, &srvSockaddr, &iBytes_Sockaddr, NULL, NULL); }
		if(((STTHServerSocket_IV4*)pvParam)->bEnde) break;
		STTHBasisServer* thstBasisServer = (STTHBasisServer*)VMBlock(sizeof(STTHBasisServer));
		thstBasisServer->csAcceptSocket = srvAcceptSocket;
		thstBasisServer->stSockAdresse.ulLange = iBytes_Sockaddr;
		thstBasisServer->stSockAdresse.vbSockaddr = VMBlock(thstBasisServer->stSockAdresse.ulLange);
		MemCopy(thstBasisServer->stSockAdresse.vbSockaddr, &srvSockaddr, thstBasisServer->stSockAdresse.ulLange);
		thstBasisServer->bIPV6 = false;
		thstBasisServer->hThread = CreateThread(NULL, 0, thBasisServer, thstBasisServer, CREATE_SUSPENDED, NULL);
		SetThreadPriority(thstBasisServer->hThread, THREAD_PRIORITY_NORMAL);
		ResumeThread(thstBasisServer->hThread);
	}

	closesocket(srvListenSocket);
	HANDLE hThread = ((STTHServerSocket_IV4*)pvParam)->hThread;
	VMFrei(vmServer, pvParam);
	CloseHandle(hThread);
	return NULL;
}
//-------------------------------------------------------------------------------------------------------------------------------------------
DWORD WINAPI thServerSocket_IV6(void* pvParam)
{
	SOCKET srvListenSocket = WSASocket(AF_INET6, SOCK_STREAM, IPPROTO_TCP, NULL, 0, WSA_FLAG_OVERLAPPED);
	if(srvListenSocket == INVALID_SOCKET){ CloseHandle(((STTHServerSocket_IV6*)pvParam)->hThread); VMFrei(vmServer, pvParam); return 1; }

	STSockAdresse* pstSockAdresse;
	if(!pBasisServer->bServer_2) pstSockAdresse = &pBasisServer->stServer.stSockaddrIV6_1;
	else pstSockAdresse = &pBasisServer->stServer.stSockaddrIV6_2;

	if(bind(srvListenSocket, (SOCKADDR*)pstSockAdresse->vbSockaddr, pstSockAdresse->ulLange) == SOCKET_ERROR){
		closesocket(srvListenSocket); CloseHandle(((STTHServerSocket_IV6*)pvParam)->hThread); VMFrei(vmServer, pvParam); return 1;
	}

	int iKeepAlive = 128; LINGER lingerWarten; lingerWarten.l_onoff = TRUE; lingerWarten.l_linger = CS_LINGERWARTEN; int iTimeOut = 10000;
	int iBuffer_Snd = SV_SENDRECVBUFFER * 10; int iBuffer_Rcv = SV_SENDRECVBUFFER * 100;
	setsockopt(srvListenSocket, SOL_SOCKET, SO_RCVBUF, (char*)&iBuffer_Rcv, BY_LONG);
	setsockopt(srvListenSocket, SOL_SOCKET, SO_SNDBUF, (char*)&iBuffer_Snd, BY_LONG);
	setsockopt(srvListenSocket, SOL_SOCKET, SO_KEEPALIVE, (char*)&iKeepAlive, BY_LONG);
	setsockopt(srvListenSocket, SOL_SOCKET, SO_LINGER, (char*)&lingerWarten, BY_ULONG);
	setsockopt(srvListenSocket, SOL_SOCKET, SO_SNDTIMEO, (char*)&iTimeOut, BY_INT);
	setsockopt(srvListenSocket, SOL_SOCKET, SO_RCVTIMEO, (char*)&iTimeOut, BY_INT);

	if(listen(srvListenSocket, SOMAXCONN) == SOCKET_ERROR){ CloseHandle(((STTHServerSocket_IV6*)pvParam)->hThread); VMFrei(vmServer, pvParam); return 1; }

	SOCKET srvAcceptSocket; SOCKADDR_STORAGE srvSockaddr = { 0 }; int iBytes_Sockaddr = sizeof(SOCKADDR_STORAGE);
	while(TRUE){
		srvAcceptSocket = SOCKET_ERROR;
		while(srvAcceptSocket == SOCKET_ERROR){ srvAcceptSocket = WSAAccept(srvListenSocket, (LPSOCKADDR)&srvSockaddr, &iBytes_Sockaddr, NULL, NULL); }
		if(((STTHServerSocket_IV6*)pvParam)->bEnde) break;
		STTHBasisServer* thstBasisServer = (STTHBasisServer*)VMBlock(sizeof(STTHBasisServer));
		thstBasisServer->csAcceptSocket = srvAcceptSocket;
		thstBasisServer->stSockAdresse.ulLange = iBytes_Sockaddr;
		thstBasisServer->stSockAdresse.vbSockaddr = VMBlock(thstBasisServer->stSockAdresse.ulLange);
		MemCopy(thstBasisServer->stSockAdresse.vbSockaddr, &srvSockaddr, thstBasisServer->stSockAdresse.ulLange);
		thstBasisServer->bIPV6 = true;
		thstBasisServer->hThread = CreateThread(NULL, 0, thBasisServer, thstBasisServer, CREATE_SUSPENDED, NULL);
		SetThreadPriority(thstBasisServer->hThread, THREAD_PRIORITY_NORMAL);
		ResumeThread(thstBasisServer->hThread);
	}

	closesocket(srvListenSocket);
	HANDLE hThread = ((STTHServerSocket_IV6*)pvParam)->hThread;
	VMFrei(vmServer, pvParam);
	CloseHandle(hThread);
	return NULL;
}
//-------------------------------------------------------------------------------------------------------------------------------------------
DWORD WINAPI thBasisServer(void* pvParam)
{
	COProtokollServer* vRePagServer = nullptr;
	vRePagServer = COProtokollServerV(vmProtokoll, ((STTHBasisServer*)pvParam)->csAcceptSocket, ((STTHBasisServer*)pvParam)->stSockAdresse, ((STTHBasisServer*)pvParam)->bIPV6);

	char c45Daten[45]; WSABUF wsAufgabe; wsAufgabe.buf = c45Daten; wsAufgabe.len = 45;
	if(pBasisServer->WSAEmpfangen_Overlapped(vRePagServer, wsAufgabe)) send(vRePagServer->scSocket, cUnbekannt, 10, 0);
	else if(wsAufgabe.len != 45) send(vRePagServer->scSocket, cUnbekannt, 10, 0);
	else{
		KeyDecrypt((PBYTE)&c45Daten[9], (PBYTE)c45Daten, 45);

		char c40Aufgabe[40];
		MemCopy(c40Aufgabe, c45Daten, 40);
		vRePagServer->stSchlussel_Klein.stSchlussel.ucVerfahren = c45Daten[40];

		STSchlusselFeile stSchlusselFeile = {0};
		stSchlusselFeile.pstSchlussel = &vRePagServer->stSchlussel_Klein.stSchlussel;
		stSchlusselFeile.llZufall = 1853855280969527491;
		stSchlusselFeile.vzDatum = COTimeV("11.12.2004");
		stSchlusselFeile.pstSchlussel->vbSchlussel = VMBlock(vmProtokoll, 16);
		ErstellSchlussel(stSchlusselFeile);
		VMFreiV(stSchlusselFeile.vzDatum);

		vRePagServer->DeCodierAufgabe(c40Aufgabe);

		long lKontrolle_1 = vRePagServer->stSchlussel_Klein.lKontrolle; // lass es so stehen
		long lKontrolle_2;

		if((lKontrolle_2 = vRePagServer->DeCodierKontrolle(c45Daten)) && lKontrolle_2 == lKontrolle_1){ // lass es so stehen
			vRePagServer->Daten(c40Aufgabe);
			if(_Version == CS_VINTERN){
				pBasisServer->pfnAufgabeIntern(vRePagServer, _Aufgabe);
			}
			else if(pBasisServer->BenutzerGultig(vRePagServer)){
				pBasisServer->pfnAufgabeExtern(vRePagServer, _Aufgabe, _Version);
			}
			else{
				char c2Ungultig[2]; c2Ungultig[0] = -1; c2Ungultig[1] = SF_KEINESITZUNG;
				WSABUF wsaBuffer; wsaBuffer.buf = c2Ungultig; wsaBuffer.len = 2;
				pBasisServer->WSASenden_Overlapped(vRePagServer, wsaBuffer);
			}
		}
		else{
			char c2Ungultig[2]; c2Ungultig[0] = -1; c2Ungultig[1] = SF_DECODIERFEHLER;
			WSABUF wsaBuffer; wsaBuffer.buf = c2Ungultig; wsaBuffer.len = 2;
			pBasisServer->WSASenden_Overlapped(vRePagServer, wsaBuffer);
#ifndef HCORE
			char c11Zahl[11]; char c46IPBuffer[46];
			COStringA asEintrag = "Decodierkontrolle: /Fehlercode: 101 /Wert: "; asEintrag += LONGtoCHAR(c11Zahl, lKontrolle_2); asEintrag += " /IPAdresse: ";
			if(!vRePagServer->bIPV6) asEintrag += inet_ntop(AF_INET, &((sockaddr_in*)vRePagServer->pstSockAdresse->vbSockaddr)->sin_addr, c46IPBuffer, 16);
			else asEintrag += inet_ntop(AF_INET6, &((sockaddr_in6*)vRePagServer->pstSockAdresse->vbSockaddr)->sin6_addr, c46IPBuffer, 46);
			LogEintrag_Server(pBasisServer->asName, asEintrag.c_Str());
#else
#ifdef PREVIEW
			char c11Zahl[11]; char c46IPBuffer[46];
			COStringA asEintrag = "Decodierkontrolle: /Fehlercode: 101 /Wert: "; asEintrag += LONGtoCHAR(c11Zahl, lKontrolle_2); asEintrag += " /IPAdresse: ";
			if(!vRePagServer->bIPV6) asEintrag += inet_ntop(AF_INET, &((sockaddr_in*)vRePagServer->pstSockAdresse->vbSockaddr)->sin_addr, c46IPBuffer, 16);
			else asEintrag += inet_ntop(AF_INET6, &((sockaddr_in6*)vRePagServer->pstSockAdresse->vbSockaddr)->sin6_addr, c46IPBuffer, 46);
			HANDLE hDatei = nullptr; ULONG ulPointer; ULONG ulKontrollBytes; int iErgebnis; char cWiederholung = 4;
			COStringA asDatum; COTime zDateiDatum;
			zDateiDatum.Now(); zDateiDatum.StrDateFormat(&asDatum, "yyMMdd"); asDatum += "_Core";
#ifdef DNSLOCAL
			COStringA asDateiName = "C:\\Daten\\Log\\") asDateiName += asDatum + ".log";
#else
			COStringA asDateiName = "C:\\Daten\\Log\\"; asDateiName += asDatum + ".log";
#endif
			zDateiDatum.StrDateTimeFormat(&asDatum, "dd'.'MM'.'yyyy' '", "HH':'mm':'ss", true); asDatum += " \""; asEintrag.Insert(&asDatum, 0);	asEintrag += "\"\n";
			do{
				try{
					hDatei = CreateFile(asDateiName.c_Str(), GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_ALWAYS,
															FILE_ATTRIBUTE_ARCHIVE | FILE_FLAG_WRITE_THROUGH, NULL);
					if(hDatei == INVALID_HANDLE_VALUE){ throw 0; }
					ulPointer = SetFilePointer(hDatei, NULL, NULL, FILE_END);
					if(ulPointer == 0xFFFFFFFF){ throw 0; }
					iErgebnis = WriteFile(hDatei, asEintrag.c_Str(), asEintrag.Length(), &ulKontrollBytes, NULL);
					if(!iErgebnis){ throw 0; }
					CloseHandle(hDatei);
					cWiederholung = 0;
				}
				catch(...){ CloseHandle(hDatei); if(!cWiederholung--) throw 0; Sleep(1000); }
			}
			while(cWiederholung);
#endif
#endif
		}
	}
	VMFreiV(vRePagServer);

	VMFrei(((STTHBasisServer*)pvParam)->stSockAdresse.vbSockaddr);
	HANDLE hThread = ((STTHBasisServer*)pvParam)->hThread;
	VMFrei(pvParam);
	CloseHandle(hThread);
	return NULL;
}                                                                            
//-------------------------------------------------------------------------------------------------------------------------------------------
DWORD WINAPI thDBStart(void* pvParam)
{
	for(BYTE ucTabelle = 0; ucTabelle < pBasisServer->ucTabAnzahl; ucTabelle++) ResumeThread(pBasisServer->phthDBTabellen[ucTabelle]);
	WaitForMultipleObjects(pBasisServer->ucTabAnzahl + 1, pBasisServer->phthDBTabellen, true, INFINITE);
	CloseHandle(pBasisServer->phthDBTabellen[pBasisServer->ucTabAnzahl]);
	VMFrei(pBasisServer->phthDBTabellen);

	if(pBasisServer->pfnDBInitalisieren) pBasisServer->pfnDBInitalisieren(); // für Core DB Start
#ifndef HCORE

	if(pBasisServer->BDoppel && !((STTHDBStart*)pvParam)->bInit){
		BYTE ucVersuche = 1; COProtokollClient* vRePagClient; char c11Zahl[11]; ULONG ulDatensatze = 0;
		COStringA asEintrag("Sitzungsliste - Anzahl übernommener Benutzer: ");
		do{
			vRePagClient = COProtokollClientV(vmProtokoll, &pBasisServer->stServer, NULL);

			bool bSendeAufgabe;
			if(!pBasisServer->bServer_2) bSendeAufgabe = vRePagClient->SendeAufgabe_Server_2(CS_SITZUNGSLISTE, CS_VINTERN);
			else bSendeAufgabe = vRePagClient->SendeAufgabe_Server_1(CS_SITZUNGSLISTE, CS_VINTERN);

			if(bSendeAufgabe){
				if(vRePagClient->NurEmpfangen() == BY_BYTE){
					if(!vRePagClient->ucInfo) vRePagClient->Lese(&vRePagClient->ucInfo, BY_BYTE);
				}
				else{
					while(vRePagClient->ulBytes){
						ulDatensatze++;
						STBenutzer* vstBenutzer = (STBenutzer*)VMBlock(vmServer, sizeof(STBenutzer));
						vRePagClient->Lese(&vstBenutzer->bit128Sitzung, BY_BIT128);
						vstBenutzer->vzLetzteAktion = COTimeV(vmServer);
						vstBenutzer->vzAnmeldung = COTimeV(vmServer);
						vRePagClient->LeseZeit(vstBenutzer->vzAnmeldung);
						vRePagClient->LeseZeit(vstBenutzer->vzLetzteAktion);
						vRePagClient->Lese(&vstBenutzer->stSockAdresse.ulLange, BY_ULONG);
						vstBenutzer->stSockAdresse.vbSockaddr = VMBlock(vmServer, vstBenutzer->stSockAdresse.vbSockaddr);
						vRePagClient->Lese(vstBenutzer->stSockAdresse.vbSockaddr, vstBenutzer->stSockAdresse.ulLange);
						vRePagClient->Lese(&vstBenutzer->ulNummer, BY_ULONG);
						vRePagClient->Lese(&vstBenutzer->ucProgramm, BY_BYTE);
						vRePagClient->Lese(&vstBenutzer->ucRechte, BY_BYTE);
						vRePagClient->Lese(&vstBenutzer->bServer_2, BY_BYTE);
						vthlstBenutzer->ThToEnd(vstBenutzer);
					}
					asEintrag += ULONGtoCHAR(c11Zahl, ulDatensatze); frLogEintrag_Client(vRePagClient, &pBasisServer->stAdminServer, asEintrag.c_Str());
				}
			}

			if(vRePagClient->ucInfo) ucVersuche--;
			else{	ucVersuche = 0;
				asEintrag += ULONGtoCHAR(c11Zahl, ulDatensatze); frLogEintrag_Client(vRePagClient, &pBasisServer->stAdminServer, asEintrag.c_Str()); }
			VMFreiV(vRePagClient);
		}
		while(ucVersuche);

		ULONG ulDBAnderungen = 0, ulDBAnderungenAnzahl;
		ucVersuche = 2;
		do{ 
			vRePagClient = COProtokollClientV(vmProtokoll, &pBasisServer->stServer, 0);

			bool bSendeAufgabe;
			if(!pBasisServer->bServer_2) bSendeAufgabe = vRePagClient->SendeAufgabe_Server_2(CS_DBSYNCHRON, CS_VINTERN);
			else bSendeAufgabe = vRePagClient->SendeAufgabe_Server_1(CS_DBSYNCHRON, CS_VINTERN);

			if(bSendeAufgabe){
				if(vRePagClient->NurEmpfangen() == BY_BYTE){
					if(!vRePagClient->ucInfo) vRePagClient->Lese(&vRePagClient->ucInfo, BY_BYTE);
				}
				else{
					BYTE ucDSAndernArt; ULONG ulBytes;
					vRePagClient->Lese(&ulDBAnderungenAnzahl, BY_ULONG);
					while(vRePagClient->ulBytes){
						ulDBAnderungen++;
						vRePagClient->Lese(&ulBytes, BY_ULONG);
						vRePagClient->Lese(&ucDSAndernArt, BY_BYTE);
						switch(ucDSAndernArt){
								case CS_DBDATENSATZANDERN   : pBasisServer->DatenSatzAndern(vRePagClient, ulBytes); break;
								case CS_DBDATENSATZEINFUGEN : pBasisServer->DatenSatzEinfugen(vRePagClient); break;
								case CS_DBDATENSATZLOSCHEN  : pBasisServer->DatenSatzLoschen(vRePagClient); break;
						}
					}
				}
				COStringA asEintrag = "DatenbankSynchron - Anzahl übernommener DBÄnderungen: "; asEintrag += ULONGtoCHAR(c11Zahl, (ulDBAnderungen));
				asEintrag += " von "; asEintrag += ULONGtoCHAR(c11Zahl, (ulDBAnderungenAnzahl)); FehlerEintrag(pBasisServer->asName, asEintrag.c_Str(), vRePagClient->ucInfo);
			}

			if(vRePagClient->ucInfo){	ucVersuche--;
				if(!ucVersuche && vRePagClient->ucInfo > PF_KEINEVERBINDUNG){ FehlerEintrag(pBasisServer->asName, "DatenbankSynchron - Fehler bei Übernahme DBÄnderungen", vRePagClient->ucInfo);	}
			}
			else ucVersuche = 0;
			VMFreiV(vRePagClient);
		}
		while(ucVersuche);
	}
#endif
	if(!pBasisServer->bServer_2 && pBasisServer->stServer.stSockaddrIV4_1.vbSockaddr){
		thstServerSocket_IV4 = (STTHServerSocket_IV4*)VMBlock(vmServer, sizeof(STTHServerSocket_IV4));
		thstServerSocket_IV4->bEnde = false;
		thstServerSocket_IV4->hThread = CreateThread(NULL, 0, thServerSocket_IV4, thstServerSocket_IV4, CREATE_SUSPENDED, NULL);
		SetThreadPriority(thstServerSocket_IV4->hThread, THREAD_PRIORITY_ABOVE_NORMAL);
		ResumeThread(thstServerSocket_IV4->hThread);
	}
	else if(pBasisServer->bServer_2 && pBasisServer->stServer.stSockaddrIV4_2.vbSockaddr){
		thstServerSocket_IV4 = (STTHServerSocket_IV4*)VMBlock(vmServer, sizeof(STTHServerSocket_IV4));
		thstServerSocket_IV4->bEnde = false;
		thstServerSocket_IV4->hThread = CreateThread(NULL, 0, thServerSocket_IV4, thstServerSocket_IV4, CREATE_SUSPENDED, NULL);
		SetThreadPriority(thstServerSocket_IV4->hThread, THREAD_PRIORITY_ABOVE_NORMAL);
		ResumeThread(thstServerSocket_IV4->hThread);
	}

	if(!pBasisServer->bServer_2 && pBasisServer->stServer.stSockaddrIV6_1.vbSockaddr){
		thstServerSocket_IV6 = (STTHServerSocket_IV6*)VMBlock(vmServer, sizeof(STTHServerSocket_IV6));
		thstServerSocket_IV6->bEnde = false;
		thstServerSocket_IV6->hThread = CreateThread(NULL, 0, thServerSocket_IV6, thstServerSocket_IV6, CREATE_SUSPENDED, NULL);
		SetThreadPriority(thstServerSocket_IV6->hThread, THREAD_PRIORITY_ABOVE_NORMAL);
		ResumeThread(thstServerSocket_IV6->hThread);
	}
	else if(pBasisServer->bServer_2 && pBasisServer->stServer.stSockaddrIV6_2.vbSockaddr){
		thstServerSocket_IV6 = (STTHServerSocket_IV6*)VMBlock(vmServer, sizeof(STTHServerSocket_IV6));
		thstServerSocket_IV6->bEnde = false;
		thstServerSocket_IV6->hThread = CreateThread(NULL, 0, thServerSocket_IV6, thstServerSocket_IV6, CREATE_SUSPENDED, NULL);
		SetThreadPriority(thstServerSocket_IV6->hThread, THREAD_PRIORITY_ABOVE_NORMAL);
		ResumeThread(thstServerSocket_IV6->hThread);
	}
 
	pBasisServer->pfnTimerStart();

#ifndef HCORE
	LogEintrag_Server(pBasisServer->asName, "Der Server wurde gestartet");
#endif

	HANDLE hThread = ((STTHDBStart*)pvParam)->hThread;
	VMFrei(pvParam);
	CloseHandle(hThread);
	return NULL;
}
//-------------------------------------------------------------------------------------------------------------------------------------------
//-------------------------------------------------------------------------------------------------------------------------------------------
COList* vthlBckAusgang;
CRITICAL_SECTION csDBSynchron;
bool bDBSynchron = false;
STTHDBCacheLoschen* vthstDBCacheLoschen;
STTHDBSynchron* vthstDBSynchron;
//-------------------------------------------------------------------------------------------------------------------------------------------
DWORD WINAPI thDBCacheLoschen(void* pvParam)
{
	while(!((STTHDBCacheLoschen*)pvParam)->bEnde){
		pBasisServer->CacheLoschen(false);
		SuspendThread(((STTHDBCacheLoschen*)pvParam)->hThread);
	}
	return NULL;
}
//-------------------------------------------------------------------------------------------------------------------------------------------
DWORD WINAPI thDBSynchron(void* pvParam)
{
	void* pvIterator;
	while(!((STTHDBSynchron*)pvParam)->bEnde){ pvIterator = vthlBckAusgang->ThIteratorToBegin_Lock();
		while(pvIterator){ 
			BYTE ucInfo;
			STTHServer2DSAndern* thstServer2DSAndern = (STTHServer2DSAndern*)VMBlock(sizeof(STTHServer2DSAndern));
			thstServer2DSAndern->heDSAndern = CreateEvent(NULL, false, false, NULL);
			thstServer2DSAndern->vbDaten = (VMBLOCK)vthlBckAusgang->Element(pvIterator);
			thstServer2DSAndern->ucInfo = DB_KEINFEHLER;
			thstServer2DSAndern->hThread = CreateThread(NULL, 0, thServer2DSAndern, thstServer2DSAndern, CREATE_SUSPENDED, NULL);
			SetThreadPriority(thstServer2DSAndern->hThread, THREAD_PRIORITY_ABOVE_NORMAL);
			ResumeThread(thstServer2DSAndern->hThread);
			if(WaitForSingleObject(thstServer2DSAndern->heDSAndern, DB_SERVER2WARTEN) == WAIT_TIMEOUT) ucInfo = SF_ZEITENDE;
			else ucInfo = thstServer2DSAndern->ucInfo;
				switch(ucInfo){
					case DB_KEINFEHLER		 : CloseHandle(thstServer2DSAndern->heDSAndern); CloseHandle(thstServer2DSAndern->hThread); 
																	 VMFrei(thstServer2DSAndern); vthlBckAusgang->DeleteFirstElement(pvIterator, true); break;
					case DB_GEANDERTEDATEN : 
					case DB_DATEIFEHLER		 : {
																			CloseHandle(thstServer2DSAndern->heDSAndern); CloseHandle(thstServer2DSAndern->hThread); 
																			VMFrei(thstServer2DSAndern);
																			vthlBckAusgang->DeleteFirstElement(pvIterator, true);

																			FehlerEintrag(pBasisServer->asName, "DBEngine_Synchronliste", ucInfo);
																			break;
																		}
					case SF_ZEITENDE			 : thstServer2DSAndern->ucInfo = SF_ZEITENDE; break;
					default                : CloseHandle(thstServer2DSAndern->heDSAndern); CloseHandle(thstServer2DSAndern->hThread); 
																	 VMFrei(thstServer2DSAndern);
																	 pvIterator = nullptr;
				}
		}
		if(!vthlBckAusgang->Number()){
			EnterCriticalSection(&csDBSynchron); bDBSynchron = false; LeaveCriticalSection(&csDBSynchron);

			LogEintrag_Server(pBasisServer->asName, "DBEngine_Synchronliste beendet");
		}
		vthlBckAusgang->ThIteratorEnd();
		SuspendThread(((STTHDBSynchron*)pvParam)->hThread);
	}

	HANDLE hThread = ((STTHDBSynchron*)pvParam)->hThread;
	VMFrei(vmServer, pvParam);
	CloseHandle(hThread);
	return NULL;
}
//-------------------------------------------------------------------------------------------------------------------------------------------
DWORD WINAPI thServer2DSAndern(void* pvParam)
{
	COProtokollClient *vRePagClient; BYTE ucVersuche = 1;
	do{ 
		vRePagClient = COProtokollClientV(vmProtokoll, &pBasisServer->stServer, 0);

		vRePagClient->Schreibe(&((STTHServer2DSAndern*)pvParam)->vbDaten[5], *(PULONG)((STTHServer2DSAndern*)pvParam)->vbDaten);

		bool bSendeAufgabe;
		if(pBasisServer->bServer_2){
			switch(*((PBYTE)&((STTHServer2DSAndern*)pvParam)->vbDaten[4])){
				case CS_DBDATENSATZANDERN: bSendeAufgabe = vRePagClient->SendeAufgabe_Server_1(CS_DBDATENSATZANDERN, CS_VINTERN); break;
				case CS_DBDATENSATZEINFUGEN: bSendeAufgabe = vRePagClient->SendeAufgabe_Server_1(CS_DBDATENSATZEINFUGEN, CS_VINTERN); break;
				case CS_DBDATENSATZLOSCHEN: bSendeAufgabe = vRePagClient->SendeAufgabe_Server_1(CS_DBDATENSATZLOSCHEN, CS_VINTERN); break;
			}
		}
		else{
			switch(*((PBYTE)&((STTHServer2DSAndern*)pvParam)->vbDaten[4])){
				case CS_DBDATENSATZANDERN: bSendeAufgabe = vRePagClient->SendeAufgabe_Server_2(CS_DBDATENSATZANDERN, CS_VINTERN); break;
				case CS_DBDATENSATZEINFUGEN: bSendeAufgabe = vRePagClient->SendeAufgabe_Server_2(CS_DBDATENSATZEINFUGEN, CS_VINTERN); break;
				case CS_DBDATENSATZLOSCHEN: bSendeAufgabe = vRePagClient->SendeAufgabe_Server_2(CS_DBDATENSATZLOSCHEN, CS_VINTERN); break;
			}
		}

		if(bSendeAufgabe){
			if(vRePagClient->Senden()){
				if(vRePagClient->Empfangen()){
					if(!vRePagClient->ucInfo) vRePagClient->Lese(&vRePagClient->ucInfo, BY_BYTE);
				}
			}
		}

		COStringA asEintrag; char c11Fehlercode[11];
		switch(vRePagClient->ucInfo){
			case DB_KEINFEHLER     : ucVersuche = 0; ((STTHServer2DSAndern*)pvParam)->ucInfo = vRePagClient->ucInfo; break;
			case DB_GEANDERTEDATEN : 
			case DB_DATEIFEHLER    : 
			default                : { ucVersuche = 0; ((STTHServer2DSAndern*)pvParam)->ucInfo = vRePagClient->ucInfo;
															 asEintrag = "DBEngine_Synchrondatensatz /Fehlercode: "; asEintrag += ULONGtoCHAR(c11Fehlercode, vRePagClient->ucInfo);
															 frLogEintrag_Client(vRePagClient, NULL, asEintrag.c_Str()); }
		}
		VMFreiV(vRePagClient);
	}
	while(ucVersuche);

	SetEvent(((STTHServer2DSAndern*)pvParam)->heDSAndern);
	if(((STTHServer2DSAndern*)pvParam)->ucInfo == SF_ZEITENDE){
		CloseHandle(((STTHServer2DSAndern*)pvParam)->heDSAndern);
		HANDLE hThread = ((STTHServer2DSAndern*)pvParam)->hThread;
		VMFrei(vmProtokoll, pvParam);
		CloseHandle(hThread);
	}
	return NULL;
}
//-------------------------------------------------------------------------------------------------------------------------------------------
DWORD WINAPI thDBCacheStart(void* pvParam)
{
	pBasisServer->LeseIndex(((STTHDBCacheStart*)pvParam)->ucTabelle);
	CloseHandle(((STTHDBCacheStart*)pvParam)->hThread);
	VMFrei(pvParam);
	return NULL;
}
//-------------------------------------------------------------------------------------------------------------------------------------------