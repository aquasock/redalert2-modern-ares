// Blowfish.dll, the installation's COM block-cipher server (CLSID_BlowfishObject,
// IBlockCipher), as a native object: RA2's BlowfishEngine (0x00435580..) creates
// it to decrypt MIX headers. The engine is TibSun code/blowfish.cpp's own
// Blowfish (the NO_BLOWFISH_DLL build of the same Westwood BLOWFISH.CPP the DLL
// wraps), adopted with its key schedule, byte order and tables.
// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2025 Electronic Arts Inc.; Copyright 2026 OpenTS contributors
// Contains material derived from Electronic Arts source code (TibSun archive,
// code/blowfish.cpp, iblockci.h, iblockci_i.c); EA's GPLv3 section 7 additional
// terms apply (THIRD_PARTY.md).
#include "ra2port/win32_port.hpp"

#include <stdint.h>
#include <string.h>

#include "ra2port/blowfish_engine.hpp"

namespace {

using ra2port::blowfish::Engine;
using ra2port::blowfish::BYTES_PER_BLOCK;
using ra2port::blowfish::MAX_KEY_LENGTH;

struct GUIDPort { uint32_t d1; uint16_t d2, d3; uint8_t d4[8]; };
const GUIDPort IID_IUnknownPort = {0, 0, 0, {0xC0, 0, 0, 0, 0, 0, 0, 0x46}};
const GUIDPort IID_IBlockCipher = {0xE0113100, 0x6A7C, 0x11D1, {0xB6, 0xF9, 0x00, 0xA0, 0x24, 0xDD, 0xAF, 0xD1}};

// IBlockCipher (TibSun iblockci.h) in the slot order the recovered IBlowfish
// declares (shared/blowfish_engine.hpp: +0x0C Set_Key .. +0x1C Decrypt).
struct BlockCipherObject {
    virtual int32_t QueryInterface(const GUIDPort *iid, void **out)
    {
        if (!memcmp(iid, &IID_IUnknownPort, sizeof *iid) || !memcmp(iid, &IID_IBlockCipher, sizeof *iid)) {
            *out = this;
            ++refs;
            return 0;
        }
        *out = nullptr;
        return (int32_t)0x80004002u;   // E_NOINTERFACE
    }
    virtual uint32_t AddRef() { return ++refs; }
    virtual uint32_t Release() { uint32_t r = --refs; if (!r) delete this; return r; }
    virtual int32_t Set_Key(int32_t length, const void *key) { engine.Submit_Key(key, length); return 0; }
    virtual int32_t get_Max_Key_Length(int32_t *length) { *length = MAX_KEY_LENGTH; return 0; }
    virtual int32_t get_Block_Size(int32_t *length) { *length = BYTES_PER_BLOCK; return 0; }
    virtual int32_t Encrypt(int32_t length, const void *plaintext, void *cyphertext)
    {
        engine.Process(plaintext, length, cyphertext, engine.P_Encrypt);
        return 0;
    }
    virtual int32_t Decrypt(int32_t length, const void *cyphertext, void *plaintext)
    {
        engine.Process(cyphertext, length, plaintext, engine.P_Decrypt);
        return 0;
    }
    virtual ~BlockCipherObject() {}
    uint32_t refs = 1;
    Engine engine;
};

}  // namespace

namespace ra2port {
// CoCreateInstance(CLSID_BlowfishObject, ...): the native server object.
int32_t create_blowfish_object(const void *iid, void **out)
{
    BlockCipherObject *object = new BlockCipherObject;
    int32_t r = object->QueryInterface((const GUIDPort *)iid, out);
    object->Release();
    return r;
}
}  // namespace ra2port
