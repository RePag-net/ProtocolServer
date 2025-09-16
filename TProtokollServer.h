/******************************************************************************
MIT License

Copyright(c) 2025 René Pagel

Filename: TProtokollServer.h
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
#include "OBasisServer.h"
//-------------------------------------------------------------------------------------------------------------------------------------------
typedef struct STTHEintragServer
{
 HANDLE hThread;
 COStringA asServerName;
 COStringA asEintrag;
} STTHEintragServer;
DWORD WINAPI thEintragServer(void* pvParam);
//-------------------------------------------------------------------------------------------------------------------------------------------
typedef struct STTHServer2Anmeldung
{
 HANDLE hThread;
 BIT128 bit128Sitzung;
} STTHServer2Anmeldung;
DWORD WINAPI thServer2Anmeldung(void* pvParam);
//-------------------------------------------------------------------------------------------------------------------------------------------
typedef struct STTHServer2Abmeldung
{
 HANDLE hThread;
 BIT128 bit128Sitzung;
 unsigned long ulBenutzer;
 unsigned char ucProgramm;
} STTHServer2Abmeldung;
DWORD WINAPI thServer2Abmeldung(void* pvParam);
//-------------------------------------------------------------------------------------------------------------------------------------------
typedef struct STTHClientWechsel
{
 HANDLE hThread;
 BIT128 bit128Sitzung;
 unsigned char ucProgramm;
} STTHClientWechsel;
DWORD WINAPI thClientWechsel(void* pvParam);
//-------------------------------------------------------------------------------------------------------------------------------------------
typedef struct STTHExternSystemAbmeldung
{
 HANDLE hThread;
 char* cstLogout;
 unsigned long ulGrosse;
} STTHExternSystemAbmeldung;
DWORD WINAPI thExternSystemAbmeldung(void* pvParam);
//-------------------------------------------------------------------------------------------------------------------------------------------
typedef struct STTHBasisServer
{
 HANDLE hThread;
 SOCKET csAcceptSocket;
 STSockAdresse stSockAdresse;
 bool bIPV6;
} STTHBasisServer;
DWORD WINAPI thBasisServer(void* pvParam);
//-------------------------------------------------------------------------------------------------------------------------------------------
typedef struct STTHDBStart
{
  HANDLE hThread;
  bool bInit;
} STTHDBStart;
DWORD WINAPI thDBStart(void* pvParam);
//-------------------------------------------------------------------------------------------------------------------------------------------
typedef struct STTHServerSocket_IV4
{
 HANDLE hThread;
 bool bEnde;
} STTHServerSocket_IV4;
DWORD WINAPI thServerSocket_IV4(void* pvParam);
extern STTHServerSocket_IV4* thstServerSocket_IV4;
//-------------------------------------------------------------------------------------------------------------------------------------------
typedef struct STTHServerSocket_IV6
{
	HANDLE hThread;
	bool bEnde;
} STTHServerSocket_IV6;
DWORD WINAPI thServerSocket_IV6(void* pvParam);
extern STTHServerSocket_IV6* thstServerSocket_IV6;
//-------------------------------------------------------------------------------------------------------------------------------------------
typedef struct STTHSitzGultig
{
 bool bEnde;
 HANDLE hThread;
} STTHSitzGultig;
//DWORD WINAPI thSitzGultig(void* pvParam);
extern STTHSitzGultig* thstSitzGultig;
//-------------------------------------------------------------------------------------------------------------------------------------------
typedef struct STTHDBCacheLoschen
{
  bool bEnde;
  HANDLE hThread;
} STTHDBCacheLoschen;
DWORD WINAPI thDBCacheLoschen(void* pvParam);
//-------------------------------------------------------------------------------------------------------------------------------------------
typedef struct STTHDBSynchron
{
  bool bEnde;
  HANDLE hThread;
} STTHDBSynchron;
DWORD WINAPI thDBSynchron(void* pvParam);
//-------------------------------------------------------------------------------------------------------------------------------------------
typedef struct STTHServer2DSAndern
{
  HANDLE hThread;
  VMBLOCK vbDaten;
  HANDLE heDSAndern;
  BYTE ucInfo;
} STTHServer2DSAndern;
DWORD WINAPI thServer2DSAndern(void* pvParam);
//-------------------------------------------------------------------------------------------------------------------------------------------
typedef struct STTHDBCacheStart
{
  HANDLE hThread;
  unsigned char ucTabelle;
} STTHDBCacheStart;
DWORD WINAPI thDBCacheStart(void* pvParam);
//-------------------------------------------------------------------------------------------------------------------------------------------
extern COList* vthlBckAusgang;
extern CRITICAL_SECTION csDBSynchron;
extern bool bDBSynchron;
extern STTHDBCacheLoschen* vthstDBCacheLoschen;
extern STTHDBSynchron* vthstDBSynchron;
//-------------------------------------------------------------------------------------------------------------------------------------------