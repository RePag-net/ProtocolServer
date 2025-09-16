/******************************************************************************
MIT License

Copyright(c) 2025 René Pagel

Filename: OProtokollServer.h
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
#include "OProtokoll.h"
//-------------------------------------------------------------------------------------------------------------------------------------------
class COProtokollServer : public COProtokoll
{    
private:

protected:

public:
	void __vectorcall COProtokollServerV(_In_ VMEMORY vmSpeicherA, _In_ SOCKET scAcceptSocket, _In_ STSockAdresse& stSockAdresse, _In_ bool& bIPV6A);
	VMEMORY __vectorcall COFreiV(void);
	bool __vectorcall Empfangen(void);
	void __vectorcall Senden(void);
	void __vectorcall SendeOK(void);
	void __vectorcall NeueSendung(void);
	void __vectorcall DeCodierAufgabe(char* c40Aufgabe);
	long __vectorcall DeCodierKontrolle(VMBLOCK vbDaten);
	void __vectorcall Daten(const char* c40Aufgabe);
	STSockAdresse* pstSockAdresse;
	unsigned long ulBenutzer;
	unsigned char ucRechte;
	bool bIPV6;

};
//-------------------------------------------------------------------------------------------------------------------------------------------
COProtokollServer* __vectorcall COProtokollServerV(_In_ VMEMORY vmSpeicher, _In_ SOCKET scAcceptSocket, _In_ STSockAdresse& stSockAdresse, _In_ bool& bIPV6);
void __vectorcall LogEintrag_Server(_In_ COStringA& asServerName, _In_ const char* pcFehlerText);
void __vectorcall FehlerEintrag(_In_ COStringA& asServerName, _In_ const char* pcFehlerText, _In_ BYTE& ucInfo);
