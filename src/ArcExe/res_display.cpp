// res_display.cpp - CBitmapRes, the .bmp picture resource.
//
// It is registered twice: for
// "bmp" files in the bmp\ folder and for "ico" files (item icons) in the
// item\ folder. Load never keeps the .bmp pixels. It turns every row into
// an RLE byte string made of runs with a 3-byte header (op, count as a
// little-endian u16):
//
//   op 0  skip count pixels (transparent), no payload
//   op 1  count x [alpha, B, G, R], blended with the screen
//   op 2  count x u16, opaque pixels in the screen's 565 or 555 format
//   op 3  count x alpha, opacity only (8-bit pictures)
//
// An 8-bit picture becomes op 0 / op 3 runs. A 24-bit picture uses a
// second 8-bit file "a_" + name as its alpha channel when there is one
// (0 = op 0, 255 = op 2, anything else = op 1); without one, magenta
// (FF 00 FF) is transparent and everything else opaque.
//
// The original local names are lost. Under /Od VC6 places the locals of
// one scope by a hash of their names, so the names here (maskName,
// bmpFile, memory, packed, work, block, ...) were picked to give
// the same stack layout as the original; the code does not depend on
// them.

#include "Common.h"
#include "App.h"
#include "Device.h"
#include "DataFile.h"
#include "MemFile.h"
#include "Music.h"
#include "BitmapRes.h"

// The two static CBitmapRes objects that register the prototypes.
void ReleaseBitmapTexture(const CBitmapRes* bmp);

IMPLEMENT_RESOURCE(CBitmapRes, "bmp", "bmp\\")
static CBitmapRes s_resourceIcon(CRegistrar(), std::string("ico"), std::string("item\\"));

CBitmapRes::CBitmapRes()
{
}

CBitmapRes::~CBitmapRes()
{
    Unload();
}

void CBitmapRes::Unload()
{
    ReleaseBitmapTexture(this);
    m_width = 0;
    m_height = 0;
    for (UINT i = 0; i < m_rows.size(); i++)
    {
        delete m_rows[i];
#if !defined(ARC_FAMILY_2001)
        // The 2001 family does not store NULL after the delete.
        m_rows[i] = 0;
#endif
    }
    m_rows.erase(m_rows.begin(), m_rows.end());
}

// Read the .bmp and build the RLE rows.
bool CBitmapRes::Load(const char* name)
{
    CDataFile bmpFile;
    CMemFile memory;
    BITMAPFILEHEADER bf;
    BITMAPINFO info;
    int y;
    BYTE* pixels;           // the 8-bit picture, or the alpha picture
    BYTE* rgb;              // the 24-bit picture, 3 bytes per pixel
    WORD* packed;           // allocated and freed, never used

    Unload();
    bmpFile.Open(name, 0);
    memory.Load(&bmpFile);
    bmpFile.Close();

    memory.Read(&bf, sizeof(BITMAPFILEHEADER));
    if (bf.bfType != 0x4D42)                    // "BM"
    {
        ShowError(name);
        return false;
    }
    memory.Read(&info, sizeof(BITMAPINFOHEADER));
    if (info.bmiHeader.biBitCount != 24 && info.bmiHeader.biBitCount != 8)
    {
        ShowError("Only 16M color format or 8bit color supported");
        return false;
    }

    m_width = (info.bmiHeader.biWidth + 3) & ~3;
    m_height = info.bmiHeader.biHeight;

    // The rows of a .bmp are stored bottom-up, each padded to 4 bytes.
    // BUG-RES-027: read each 24-bit row using the file's 4-byte-aligned row stride instead of m_width * 3.
    if (info.bmiHeader.biBitCount != 8)
    {
        int rowBytes = info.bmiHeader.biWidth * 3;
        int fileStride = (rowBytes + 3) & ~3;
        rgb = new BYTE[m_width * m_height * 3];
        packed = new WORD[m_width * m_height];
        for (y = m_height - 1; y >= 0; y--)
        {
            memset(rgb + y * m_width * 3, 0, m_width * 3);
            memory.Seek(bf.bfOffBits + (m_height - 1 - y) * fileStride, 0);
            memory.Read(rgb + y * m_width * 3, rowBytes);
        }
    }
    else
    {
        pixels = new BYTE[m_width * m_height];
        memory.Seek(bf.bfOffBits, 0);
        for (y = m_height - 1; y >= 0; y--)
        {
            memset(pixels + y * m_width, 0, m_width);
            memory.Read(pixels + y * m_width, m_width);
        }
    }
    memory.Free();

    if (info.bmiHeader.biBitCount == 8)
    {
        // BUG-RES-024: heap-allocate the RLE row buffer sized for m_width instead of a fixed 2048-byte stack array.
        BYTE* block = new BYTE[m_width * 4 + 4];
        // 8-bit: 0 is transparent (op 0), any other value is an opacity
        // (op 3).
        for (y = 0; y < m_height; y++)
        {
            int size = 0;
            int x = 0;
            int i;

            while (x < m_width)
            {
                BYTE* in = pixels + y * m_width + x;
                int value = *in++;
                WORD count = 0;
                if (value < 1)
                {
                    while (value < 1 && x + count < m_width)
                    {
                        // Do not read past the end of the row.
                        value = (x + count + 1 < m_width) ? *in : 0;
                        in++;
                        count++;
                    }
                    block[size++] = 0;
                    // LOBYTE/HIBYTE: VC98 emits a byte load and a SAR (DVD, China); the
                    // February 2003 Platform SDK casts to DWORD_PTR (RotP 0x42ED61).
                    block[size++] = LOBYTE(count);
                    block[size++] = HIBYTE(count);
                }
                else
                {
                    while (value >= 1 && x + count < m_width)
                    {
                        value = (x + count + 1 < m_width) ? *in : 0;
                        in++;
                        count++;
                    }
                    block[size++] = 3;
                    block[size++] = LOBYTE(count);
                    block[size++] = HIBYTE(count);
                    BYTE* src = pixels + y * m_width + x;
                    for (i = 0; i < count; i++)
                        block[size++] = *src++;
                }
                x += count;
            }
            BYTE* encoded = new BYTE[size];
            memcpy(encoded, block, size);
            m_rows.push_back(encoded);
        }
        delete[] block;
        delete pixels;
        pixels = 0;
        return true;
    }

    // BUG-RES-025: validate g_gBitMask once before encoding 24-bit pixels.
    if (g_gBitMask != 0x7E0 && g_gBitMask != 0x3E0)
    {
        ShowError("GBitMask is Unexpected value");
        delete[] rgb;
        delete[] packed;
        return false;
    }

    std::string maskName = std::string("a_") + std::string(name);
    if (!FileExists(maskName.c_str()))
    {
        // BUG-RES-024: heap-allocate the RLE row buffer sized for m_width instead of a fixed 2048-byte stack array.
        BYTE* work = new BYTE[m_width * 5 + 4];
        // 24-bit without an alpha picture: magenta is transparent.
        for (y = 0; y < m_height; y++)
        {
            int size = 0;
            BYTE* first;
            BYTE* rle;
            int x = 0;
            int k = 0;
            int len;
            BYTE* cur;

            // The original is written with labels here, not with a loop
            // statement (the jumps show "if (...) goto").
        nextRun:
            cur = rgb + (y * m_width + x) * 3;
            for (len = 0; x < m_width; len++, x++)
            {
                int b = cur[0];
                int g = cur[1];
                int r = cur[2];
                if (r != 0xFF || g != 0 || b != 0xFF)
                    break;
                cur += 3;
            }
            if (len > 0)
            {
                work[size++] = 0;
                work[size++] = LOBYTE(len);
                work[size++] = HIBYTE(len);
            }
            if (x >= m_width)
                goto rowDone;

            cur = rgb + (y * m_width + x) * 3;
            first = cur;
            for (len = 0; x < m_width; len++, x++)
            {
                int b = cur[0];
                int g = cur[1];
                int r = cur[2];
                if (r == 0xFF && g == 0 && b == 0xFF)
                    break;
                cur += 3;
            }
            work[size++] = 2;
            work[size++] = LOBYTE(len);
            work[size++] = HIBYTE(len);
            cur = first;
            for (k = 0; k < len; k++)
            {
                WORD col = 0;
                int b = cur[0];
                int g = cur[1];
                int r = cur[2];
                if (g_gBitMask == 0x7E0)
                    // BUG-RES-028: keep all 6 green bits (0x7E0) in 565 format.
                    col = ((r << 8) & 0xF800) | ((g << 3) & 0x7E0) | ((b >> 3) & 0x1F);
                else if (g_gBitMask == 0x3E0)
                    col = ((r << 7) & 0x7C00) | ((g << 2) & 0x3E0) | ((b >> 3) & 0x1F);
                work[size++] = LOBYTE(col);
                work[size++] = HIBYTE(col);
                cur += 3;
            }
            if (x < m_width)
                goto nextRun;

        rowDone:
            rle = new BYTE[size];
            memcpy(rle, work, size);
            m_rows.push_back(rle);
        }
        delete[] work;
    }
    else
    {
        // 24-bit with an alpha picture "a_" + name (8-bit).
        bmpFile.Open(maskName.c_str(), 0);
        memory.Load(&bmpFile);
        bmpFile.Close();

        memory.Read(&bf, sizeof(BITMAPFILEHEADER));
        if (bf.bfType != 0x4D42)
        {
            // BUG-RES-023: free colour buffers and memory file on bad alpha picture.
            ShowError(maskName.c_str());
            memory.Free();
            delete[] rgb;
            delete[] packed;
            return false;
        }
        memory.Read(&info, sizeof(BITMAPINFOHEADER));
        if (info.bmiHeader.biBitCount != 8)
        {
            // BUG-RES-023: free colour buffers and memory file on non-8-bit alpha picture.
            ShowError("Only 256 color format supported");
            memory.Free();
            delete[] rgb;
            delete[] packed;
            return false;
        }

        // BUG-RES-026: verify alpha dimensions match the colour picture and size with rounded m_width.
        if (((info.bmiHeader.biWidth + 3) & ~3) != m_width
            || info.bmiHeader.biHeight != m_height)
        {
            ShowError(maskName.c_str());
            memory.Free();
            delete[] rgb;
            delete[] packed;
            return false;
        }
        pixels = new BYTE[m_width * m_height];
        memory.Seek(bf.bfOffBits, 0);
        for (y = m_height - 1; y >= 0; y--)
        {
            memset(pixels + y * m_width, 0, m_width);
            memory.Read(pixels + y * m_width, m_width);
        }
        memory.Free();

        // BUG-RES-024: heap-allocate the RLE row buffer sized for m_width instead of a fixed 2048-byte stack array.
        BYTE* work = new BYTE[m_width * 7 + 4];
        for (y = 0; y < m_height; y++)
        {
            int size = 0;
            BYTE* rle;
            int x = 0;

            while (x < m_width)
            {
                BYTE* ap = pixels + y * m_width + x;
                int alpha = *ap++;
                WORD count = 0;
                if (alpha < 1)
                {
                    while (alpha < 1 && x + count < m_width)
                    {
                        alpha = (x + count + 1 < m_width) ? *ap : 0;
                        ap++;
                        count++;
                    }
                    work[size++] = 0;
                    work[size++] = LOBYTE(count);
                    work[size++] = HIBYTE(count);
                }
                else if (alpha == 0xFF && x + count < m_width)
                {
                    while (alpha == 0xFF && x + count < m_width)
                    {
                        alpha = (x + count + 1 < m_width) ? *ap : 0;
                        ap++;
                        count++;
                    }
                    work[size++] = 2;
                    work[size++] = LOBYTE(count);
                    work[size++] = HIBYTE(count);
                    BYTE* cur = rgb + (y * m_width + x) * 3;
                    for (int i = 0; i < count; i++)
                    {
                        WORD col = 0;
                        int b = cur[0];
                        int g = cur[1];
                        int r = cur[2];
                        if (g_gBitMask == 0x7E0)
                            // BUG-RES-028: keep all 6 green bits (0x7E0) in 565 format.
                            col = ((r << 8) & 0xF800) | ((g << 3) & 0x7E0) | ((b >> 3) & 0x1F);
                        else if (g_gBitMask == 0x3E0)
                            col = ((r << 7) & 0x7C00) | ((g << 2) & 0x3E0) | ((b >> 3) & 0x1F);
                        work[size++] = LOBYTE(col);
                        work[size++] = HIBYTE(col);
                        cur += 3;
                    }
                }
                else
                {
                    while (alpha != 0xFF && alpha >= 1 && x + count < m_width)
                    {
                        alpha = (x + count + 1 < m_width) ? *ap : 0;
                        ap++;
                        count++;
                    }
                    work[size++] = 1;
                    work[size++] = LOBYTE(count);
                    work[size++] = HIBYTE(count);
                    BYTE* p2 = rgb + (y * m_width + x) * 3;
                    BYTE* ap2 = pixels + y * m_width + x;
                    for (int i = 0; i < count; i++)
                    {
                        int b = p2[0];
                        int g = p2[1];
                        int r = p2[2];
                        work[size++] = *ap2;
                        work[size++] = (BYTE)b;
                        work[size++] = (BYTE)g;
                        work[size++] = (BYTE)r;
                        p2 += 3;
                        ap2++;
                    }
                }
                x += count;
            }
            rle = new BYTE[size];
            memcpy(rle, work, size);
            m_rows.push_back(rle);
        }
        delete[] work;
        delete pixels;
        pixels = 0;
    }

    delete rgb;
    delete packed;
    rgb = 0;
    packed = 0;
    return true;
}
