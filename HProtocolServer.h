/******************************************************************************
MIT License

Copyright(c) 2025 René Pagel

Filename: HProtocolServer.h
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
#include "targetver.h"

#define WIN32_LEAN_AND_MEAN             // Selten verwendete Komponenten aus Windows-Headern ausschließen

#include "winsock2.h"
#include "Ws2tcpip.h"
#include "Bcrypt.h"
#include "Fieldsizes.h"
#include "CompSys.h"
using namespace RePag::System;

#include "ProgIntern.h"
#include "Cryptography.h"
#include "Server.h"
#include "OProtokollClient.h"
#include "DNS.h"
#include "Login.h"

__declspec(dllimport) VMBLOCK vbProgIntern;
void __vectorcall RotIntern(char* pcProgIntern, bool bRechts);

void __vectorcall KeyDecrypt(BIT128 bit128Key, PBYTE pucCrypthText, USHORT usBytes);
void __vectorcall KeyEncrypt(BIT128 bit128Key, PBYTE pucCrypthText, USHORT usBytes);

char* __vectorcall AES_CBC_Encrypt(_In_ const void* vmSpeicher, _In_ const void* pvPlainText, _Inout_ unsigned long& ulBytes,
                                   _In_ unsigned char auc16IVec[16], _In_ unsigned char auc256Key[256]);
char* __vectorcall AES_CBC_Decrypt(_In_ const void* vmSpeicher, _In_ const void* pvChipperText, _Inout_ unsigned long& ulBytes,
                                   _In_ unsigned char auc16IVec[16], _In_ unsigned char auc256Key[256]);