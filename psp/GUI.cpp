#include <pspgu.h>
#include <pspgum.h>

#include <malloc.h>

#include "GUI.h"

#define TEXTURE_FLAGS (GU_TEXTURE_16BIT | GU_VERTEX_16BIT | GU_TRANSFORM_2D)

const int POS_APP[6][2] = {
    {  70 , 50},
    { 220 , 50},
    { 370 , 50},

    { 70 , 170},
    {220 , 170},
    {370 , 170}
};

struct DispVertex
{
	u16 u, v;
	s16 x, y, z;
};

void* glist = memalign(16, 2048);

Icon menu [2][3];

int oldPage = 0, oldPos = -1;

char * selectionToChar(int selection)
{
    switch (selection)
    {
        case 1:  return  "  0.5KB"; //  0.5KB
        case 2:  return  "    8KB"; //    8KB
        case 3:  return  "   32KB"; //   32KB
        case 4:  return  "   64KB"; //   64KB
        case 5:  return  "  128KB"; //  128KB
        case 6:  return  "  256KB"; //  256KB
        case 7:  return  "  512KB"; //  512KB
        case 8:  return  " 1024KB"; // 1024KB
        case 9:  return  " 8192KB"; // 8192KB
        default: return  "    0KB"; // None
    }
}

bool getRomIcon(const char * filename, int i, int j)
{
    if (!filename || i < 0 || i >= 2 || j < 0 || j >= 3) return false;
    char rompath[sizeof("ROMS/") + sizeof(((f_name*)0)->name)];
    char title[0xD] = {};

	if (snprintf(rompath, sizeof(rompath), "ROMS/%s", filename) >= (int)sizeof(rompath)) return false;

    // Attempt to open the ROM
    FILE *rom = fopen(rompath, "rb");
    if (!rom) return false;

    if (fread(title, 1, 0xC, rom) != 0xC || fseek(rom, 0x68, SEEK_SET) != 0) {
        fclose(rom);
        return false;
    }
    title[0xC] = 0;

    // Validate the icon header and all reads before decoding the texture.
    uint32_t offset = 0;
    if (fread(&offset, sizeof(offset), 1, rom) != 1 || fseek(rom, 0x20 + offset, SEEK_SET) != 0) {
        fclose(rom);
        return false;
    }
    uint8_t data[512] = {};
    uint16_t palette[16] = {};
    if (fread(data, 1, sizeof(data), rom) != sizeof(data) || fseek(rom, 0x220 + offset, SEEK_SET) != 0 ||
        fread(palette, sizeof(uint16_t), 16, rom) != 16) {
        fclose(rom);
        return false;
    }

    fclose(rom);

    // Get each pixel's 5-bit palette color and convert it to 8-bit
    u16 tiles[32 * 32];
    for (int i = 0; i < 32 * 32; i++)
    {
        uint8_t index = (i & 1) ? ((data[i / 2] & 0xF0) >> 4) : (data[i / 2] & 0x0F);
        uint8_t r = index ? ((palette[index] >>  0) & 0x1F) : 0xFFFF;
        uint8_t g = index ? ((palette[index] >>  5) & 0x1F) : 0xFFFF;
        uint8_t b = index ? ((palette[index] >> 10) & 0x1F) : 0xFFFF;
        tiles[i] = (1 << 15) | (b << 10) | (g << 5) | r;
    } 
    
    u16 texture[32 * 32];

    // Rearrange the pixels from 8x8 tiles to a 32x32 texture
    for (int i = 0; i < 4; i++)
    {
        for (int j = 0; j < 8; j++)
        {
            for (int k = 0; k < 4; k++)
                memcpy(&texture[256 * i + 32 * j + 8 * k], &tiles[256 * i + 8 * j + 64 * k], 8 * sizeof(u16));
        }
    }

    menu[i][j].MEMSetIcon(texture);
    menu[i][j].SetIconName(title);

    return true;
}

void GetRomIcon(const f_list * files, int page){
    if (!files || page < 1) return;
    const int start = (page - 1) * 6;
    for (int i = 0; i < 2; i++) {
        for (int j = 0; j < 3; j++) {
            const int index = start + i * 3 + j;
            if (index < files->cnt) getRomIcon(files->fname[index].name, i, j);
            else {
                menu[i][j].ClearIcon(0);
                menu[i][j].SetIconName("");
            }
        }
    }
}

void DrawIcon(u16 x, u16 y, u8 line, u8 sprX, bool PointerOn) {

	sceGuColor(0xffffffff);

	struct DispVertex* vertices = (struct DispVertex*)sceGuGetMemory(2 * sizeof(struct DispVertex));

	sceGuTexMode(GU_PSM_5551, 0, 0, 0);
	sceGuTexImage(0, ICON_SZ, ICON_SZ, ICON_SZ, menu[line][sprX].GetIconData());
	sceGuTexFunc(GU_TFX_REPLACE, GU_TCC_RGB);
	sceGuTexFilter(GU_LINEAR, GU_LINEAR);
	sceGuTexWrap(GU_CLAMP,GU_CLAMP);

	vertices[0].u = 0;
	vertices[0].v = 0;
	vertices[0].x = x;
	vertices[0].y = PointerOn ? y - 20 : y;
	vertices[0].z = 0;

	vertices[1].u = ICON_SZ;
	vertices[1].v = ICON_SZ;
	vertices[1].x = x + ICON_SZ + 15;
	vertices[1].y = (PointerOn ? y - 20 : y) + ICON_SZ + 15;
	vertices[1].z = 0;

	sceKernelDcacheWritebackInvalidateAll();
	sceGuDrawArray(GU_SPRITES, TEXTURE_FLAGS, 2, NULL, vertices);

}

void GUI_Init(){
}

void DrawROMList(const f_list * files, int page, int pos) {

    if (!files) return;
    const int maxPage = files->cnt > 0 ? (files->cnt + 5) / 6 : 1;
    if (page < 1) page = 1;
    if (page > maxPage) page = maxPage;
    if (files->cnt > 0 && (pos < 0 || pos >= files->cnt - ((page - 1) * 6))) pos = 0;
    if (files->cnt == 0) pos = -1;

    sceGuStart(GU_DIRECT, glist);

    sceGuEnable(GU_TEXTURE_2D);

    if (oldPage != page){
        oldPage = page;
        GetRomIcon(files, page);
    }

    if (pos != oldPos)
        sceGuClear(GU_COLOR_BUFFER_BIT);

    oldPos = pos;

    for (int i = 0; files->cnt > 0 && i + ((page-1)*6) < files->cnt && i < 6; i++){

        const int r = (i+1)/4; 
        const int c = i%3; 

        DrawIcon(POS_APP[i][0],POS_APP[i][1], r, c, (i==pos));
    }

    sceGuDisable(GU_TEXTURE_2D);

    sceGuFinish();
	sceGuSync(GU_SYNC_FINISH, GU_SYNC_WHAT_DONE);
}

void ShowSettings(){

    sceGuStart(GU_DIRECT, glist);

    sceGuEnable(GU_TEXTURE_2D);
    sceGuDisable(GU_TEXTURE_2D);

    sceGuFinish();
	sceGuSync(GU_SYNC_FINISH, GU_SYNC_WHAT_DONE);
}