/******************************************************************************
MIT License

Copyright(c) 2025 René Pagel

Filename: OProtokollServer.cpp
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
//-------------------------------------------------------------------------------------------------------------------------------------------
COProtokollServer* __vectorcall COProtokollServerV(_In_ VMEMORY vmSpeicher, _In_ SOCKET scAcceptSocket, _In_ STSockAdresse& stSockAdresse, _In_ bool& bIPV6)
{
	COProtokollServer* vProtokollServer = (COProtokollServer*)VMBlock(vmSpeicher, sizeof(COProtokollServer));
	vProtokollServer->COProtokollServerV(vmSpeicher, scAcceptSocket, stSockAdresse, bIPV6);
	return vProtokollServer;
}
//-------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall LogEintrag_Server(_In_ COStringA& asServerName, _In_ const char* pcLogEintrag)
{
#ifndef HCORE
	STTHEintragServer* thstEintrag = (STTHEintragServer*)VMBlock(sizeof(STTHEintragServer));
	thstEintrag->asServerName = asServerName;
	thstEintrag->asEintrag = pcLogEintrag;
	thstEintrag->hThread = CreateThread(NULL, 0, thEintragServer, thstEintrag, CREATE_SUSPENDED, NULL);
	SetThreadPriority(thstEintrag->hThread, THREAD_PRIORITY_ABOVE_NORMAL);
	ResumeThread(thstEintrag->hThread);
#endif
}
//-------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall FehlerEintrag(_In_ COStringA& asServerName, _In_ const char* pcFehlerText, _In_ BYTE& ucInfo)
{
	char c11Fehlercode[11]; COStringA asEintrag(pcFehlerText); asEintrag += " /Fehlercode: ";
	switch(ucInfo){
		case DB_KEINSUCHPARAM: asEintrag += "Keine Suchparameter"; break;
		case DB_KEINEANDERUNG: asEintrag += "Keine Änderung"; break;
		case DB_DATENFEHLER: asEintrag += "Datenfehler"; break;
		case DB_GEANDERTEDATEN:	asEintrag += "Zwischenzeitlich geänderte Daten"; break;
		case DB_DATEIFEHLER: asEintrag += "Dateifehler"; break;
		case DB_KEINEDATEN:	asEintrag += "Keine Daten"; break;
		default: asEintrag += ULONGtoCHAR(c11Fehlercode, ucInfo);
	}
#ifndef HCORE
	STTHEintragServer* thstEintrag = (STTHEintragServer*)VMBlock(sizeof(STTHEintragServer));
	thstEintrag->asServerName = asServerName;
	thstEintrag->asEintrag = asEintrag;
	thstEintrag->hThread = CreateThread(NULL, 0, thEintragServer, thstEintrag, CREATE_SUSPENDED, NULL);
	SetThreadPriority(thstEintrag->hThread, THREAD_PRIORITY_ABOVE_NORMAL);
	ResumeThread(thstEintrag->hThread);
#endif
}
//-------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COProtokollServer::COProtokollServerV(_In_ VMEMORY vmSpeicherA, _In_ SOCKET scAcceptSocket, _In_ STSockAdresse& stSockAdresse, _In_ bool& bIPV6A)
{
	COProtokollV(vmSpeicherA);

	scSocket = scAcceptSocket;
	
	int iKeepAlive = 128; LINGER lingerWarten; lingerWarten.l_onoff = TRUE; lingerWarten.l_linger = CS_LINGERWARTEN; int iTimeOut = 1000;
	int iBuffer_Snd = SV_SENDRECVBUFFER * 10; int iBuffer_Rcv = SV_SENDRECVBUFFER * 100;
	setsockopt(scSocket, SOL_SOCKET, SO_SNDBUF, (char*)&iBuffer_Snd, BY_INT);
	setsockopt(scSocket, SOL_SOCKET, SO_RCVBUF, (char*)&iBuffer_Rcv, BY_INT);
	setsockopt(scSocket, SOL_SOCKET, SO_KEEPALIVE, (char*)&iKeepAlive, BY_INT);
	setsockopt(scSocket, SOL_SOCKET, SO_LINGER, (char*)&lingerWarten, BY_INT);
	setsockopt(scSocket, SOL_SOCKET, SO_SNDTIMEO, (char*)&iTimeOut, BY_INT);
	setsockopt(scSocket, SOL_SOCKET, SO_RCVTIMEO, (char*)&iTimeOut, BY_INT);

	pstSockAdresse = &stSockAdresse;
	bIPV6 = bIPV6A;
	ulBenutzer = 0;
	ucRechte = 0;
	ap16AES_CryptKeys = nullptr;
	vbSende_Plain = nullptr;

	ulBytes = 45;
}
//-------------------------------------------------------------------------------------------------------------------------------------------
VMEMORY __vectorcall COProtokollServer::COFreiV(void)
{
	if(scSocket) shutdown(scSocket, SD_BOTH);
#ifndef HCORE
	VMFrei(vmSpeicher, vbProgInternA);
#endif
	return ((COProtokoll*)this)->COFreiV();
}
//-------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COProtokollServer::DeCodierAufgabe(char* c40Aufgabe)
{
	Codiere(false, c40Aufgabe, 40);
}
//-------------------------------------------------------------------------------------------------------------------------------------------
long __vectorcall COProtokollServer::DeCodierKontrolle(VMBLOCK vbDaten)
{
	//return *(long*)Codiere(false, &vbDaten[19], 4);
	if(Codiere(false, &vbDaten[41], BY_ULONG)) return *(long*)&vbDaten[41];
	else return NULL;
}
//-------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COProtokollServer::Daten(const char* c40Aufgabe)
{
	//pstSchlussel_Daten->ucVerfahren = c18Aufgabe[0];
	MemCopy(bit128Sitzung, &c40Aufgabe[2], BY_BIT128);
	MemCopy(bit128Core_Client, &c40Aufgabe[20], BY_BIT128);
	MemCopy(&ulBytes, &c40Aufgabe[36], BY_ULONG);
}
//-------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COProtokollServer::NeueSendung(void)
{
	ulBytes = 0; ulPosition = 0;
	vbSende_Plain = VMBlock(vmSpeicher, SV_PAKETGROSSE);
}
//-------------------------------------------------------------------------------------------------------------------------------------------
bool __vectorcall COProtokollServer::Empfangen(void)
{
	EmpfangeSendung();
	if(ucInfo) return false;
	return true;
}
//-------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COProtokollServer::Senden(void)
{
	if(ucInfo){
		if(ulBytes > SV_PAKETGROSSE && vlstPaket_Plain){
			void* pvIterator = vlstPaket_Plain->IteratorToBegin();
			while(pvIterator){
				VMFrei(vmSpeicher, ((STPaket*)vlstPaket_Plain->Element(pvIterator))->vbDaten);
				vlstPaket_Plain->DeleteFirstElementS(pvIterator, true);
			}
			VMFreiV(vlstPaket_Plain); vlstPaket_Plain = nullptr;
		}
		if(vbSende_Plain) VMFrei(vmSpeicher, vbSende_Plain);

		ulBytes = 0; ulPosition = 0;
		vbSende_Plain = VMBlock(vmSpeicher, BY_BYTE);
		Schreibe(&ucInfo, BY_BYTE);
	}
	else if(!vbSende_Plain){ 
		ulBytes = 0; ulPosition = 0;
	  vbSende_Plain = VMBlock(vmSpeicher, BY_BYTE);
		Schreibe(&ucInfo, BY_BYTE);
	}

	ULONG ulBytes_Crypt;
	if(ulBytes > SV_PAKETGROSSE) ulBytes_Crypt = ulBytes;
	else{
		if((ulBytes % 16)){ ulBytes_Crypt = ulBytes / 16;	ulBytes_Crypt++; ulBytes_Crypt *= 16;	ulBytes_Crypt += 16; }
		else if(ulBytes) ulBytes_Crypt = ulBytes + 16;
		else ulBytes_Crypt = 32;
	}
	WSABUF wsaBytes; wsaBytes.len = BY_ULONG; wsaBytes.buf = Codiere(true, &ulBytes_Crypt, BY_ULONG); 
	if(WSASenden_Overlapped(wsaBytes)) return;
	SendeSendung();
}
//-------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COProtokollServer::SendeOK(void)
{
	ulBytes = 0; ulPosition = 0;
	if(vbSende_Plain) VMFrei(vmSpeicher, vbSende_Plain);
	vbSende_Plain = VMBlock(vmSpeicher, BY_BYTE);
	ucInfo = 0; Schreibe(&ucInfo, BY_BYTE);
}
//-------------------------------------------------------------------------------------------------------------------------------------------