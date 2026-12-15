#ifndef WEBPGMS
#define WEBPGMS
#define GMexport extern "C" __declspec (dllexport)
#define GMS_true 1
#define GMS_false 0
#include <webp/decode.h>
#include <unordered_map>
#include <fstream>
#include <windows.h>
#include <string>
using namespace std;
wstring c_path;
string CHANTARGET = "";

struct uwbp
{
    unsigned char* pixels; //DECODE
    vector<unsigned char> data; //BUNDLE
    int width;
    int height;
};
static unordered_map<string, uwbp> imgmap;

wstring utf8ToWide(const char* str) { //allow non-ascii characters in the directory
    int len = MultiByteToWideChar(CP_UTF8, 0, str, -1, NULL, 0);
    if (len <= 0)
        return wstring();
    wstring strwide(len, 0);
    MultiByteToWideChar(CP_UTF8, 0, str, -1, &strwide[0], len);
    strwide.pop_back();
    return strwide;
}

GMexport double webp_load(char* fname, double cache_load) //decodes webp data to store on RAM or on a cache directory for decoded files
{
    wstring wpath = utf8ToWide(fname);
    ofstream apnd;
    if (cache_load) //a CSV file is written for mapping the display dimensions for each file
        apnd.open(c_path + L"map", ios::app);
    ifstream file(wpath, ios::binary);
    if (!file.is_open())
        return GMS_false;
    char filesign[4];
    if (!file.read(filesign, 4))
        return GMS_false;
    if (memcmp(filesign, "WPCK", 4) != 0)
        return GMS_false;
    uint32_t count = 0;
    if (!file.read((char*)&count, 4))
        return GMS_false;
    int loaded = 0;
    for (uint32_t i = 0; i < count; i++)
    {
        uint16_t name_len = 0;
        if (!file.read((char*)&name_len, 2))
            break;
        string name(name_len, '\0');
        if (name_len > 0 && !file.read(&name[0], name_len))
            break;
        uint32_t data_len = 0;
        if (!file.read((char*)&data_len, 4))
            break;
        vector<unsigned char> data(data_len);
        if (data_len > 0 && !file.read((char*)data.data(), data_len))
            break;
        int w = 0, h = 0;
        unsigned char* pixels = (CHANTARGET == "RGBA") ? WebPDecodeRGBA(data.data(), data.size(), &w, &h) : WebPDecodeBGRA(data.data(), data.size(), &w, &h);
        if (!pixels)
            continue;
        if (cache_load) //writes decoded data to a cache directory
        {
            CreateDirectoryW((c_path + L"/cache").c_str(), NULL);
            wstring wstr(name.begin(), name.end());
            wstring dname = c_path + L"/cache/" + wstr;
            ofstream MyFile(dname, ios::binary);
            MyFile.write(reinterpret_cast<const char*>(pixels), w * h * 4);
            MyFile.close();
            apnd << name + "," + to_string(w) + "," + to_string(h) + "\n"; //append CSV
            WebPFree(pixels);
            continue;
        }
        uwbp img;
        img.pixels = pixels;
        img.width = w;
        img.height = h;
        imgmap[name] = img;
        loaded++;
    }
    apnd.close();
    return (double)loaded;
}

GMexport double bundle_load(char* fname) //loads a bundle file to RAM to later decode webp data synchronously
{
    wstring wpath = utf8ToWide(fname);
    ifstream file(wpath, ios::binary);
    if (!file.is_open())
        return GMS_false;
    char filesign[4];
    if (!file.read(filesign, 4))
        return GMS_false;
    if (memcmp(filesign, "WPCK", 4) != 0)
        return GMS_false;
    uint32_t count = 0;
    if (!file.read((char*)&count, 4))
        return GMS_false;
    int loaded = 0;
    for (uint32_t i = 0; i < count; i++)
    {
        uint16_t name_len = 0;
        if (!file.read((char*)&name_len, 2))
            break;
        string name(name_len, '\0');
        if (name_len > 0 && !file.read(&name[0], name_len))
            break;
        uint32_t data_len = 0;
        if (!file.read((char*)&data_len, 4))
            break;
        vector<unsigned char> data(data_len);
        if (data_len > 0 && !file.read((char*)data.data(), data_len))
            break;
        int w = 0, h = 0;
        if (!WebPGetInfo(data.data(), data.size(), &w, &h))
            continue;
        uwbp img;
        img.data = move(data);
        img.width = w;
        img.height = h;
        imgmap[name] = move(img);
        loaded++;
    }
    return (double)loaded;
}

GMexport double webp_get_width(char* name) //can return width for decoded or bundled
{
    auto item = imgmap.find(string(name));
    if (item == imgmap.end())
        return GMS_false;
    return item->second.width;
}

GMexport double webp_get_height(char* name) //can return height for decoded or bundled
{
    auto item = imgmap.find(string(name));
    if (item == imgmap.end())
        return GMS_false;
    return item->second.height;
}

GMexport double webp_decode(char* name, char* buffer_address) //decodes to a buffer set in GML
{
    auto item = imgmap.find(string(name));
    if (item == imgmap.end())
        return GMS_false;
    WebPDecoderConfig config;
    if (!WebPInitDecoderConfig(&config)) {
        return GMS_false;
    }
    config.options.use_threads = 1;
    config.output.colorspace = (CHANTARGET == "RGBA") ? MODE_RGBA : MODE_BGRA;
    VP8StatusCode status = WebPDecode(item->second.data.data(), item->second.data.size(), &config);
    if (status != VP8_STATUS_OK) {
        return GMS_false;
    }
    memcpy(buffer_address, config.output.u.RGBA.rgba, config.output.u.RGBA.size);
    WebPFreeDecBuffer(&config.output);
    return GMS_true;
}

GMexport double webp_copy_to_buffer(char* name, char* buffer_address) //copies decoded data to a buffer set in GML
{
    auto item = imgmap.find(string(name));
    if (item == imgmap.end())
        return GMS_false;
    uwbp& img = item->second;
    size_t pixelCount = (size_t)img.width * (size_t)img.height;
    unsigned char* dest = (unsigned char*)buffer_address;
    memcpy(dest, img.pixels, pixelCount * 4);
    return GMS_true;
}

GMexport double webp_place_buffer(char* fname, char* buffer_address) //copies a cached file to a buffer set in GML
{
    wstring wpath = utf8ToWide(fname);
    ifstream file(wpath, ios::binary);
    if (!file.is_open())
        return GMS_false;
    file.seekg(0, ios::end);
    streamsize file_size = file.tellg();
    file.seekg(0, ios::beg);
    file.read(buffer_address, file_size);
    if (file.gcount() != file_size)
        return GMS_false;
    return GMS_true;
}

GMexport double webp_free(char* name) //free decoded data by filename
{
    auto item = imgmap.find(string(name));
    if (item == imgmap.end())
        return GMS_false;
    WebPFree(item->second.pixels);
    imgmap.erase(item);
    return GMS_true;
}

GMexport double webp_free_all()
{
    for (auto& item : imgmap)
    {
        if (item.second.pixels)
            WebPFree(item.second.pixels);
    }
    imgmap.clear();
    return GMS_true;
}

GMexport double webp_assign_dir(char* dpath) //assigns a custom path for the cache folder in GML (preferably appdata local)
{
    c_path = utf8ToWide(dpath);
    return GMS_true;
}

//init

GMexport void webp_initBGRA() //for GMS1
{
    CHANTARGET = "BGRA";
}

GMexport void webp_initRGBA() //for GMS2
{
    CHANTARGET = "RGBA";
}

//async (TODO)

#endif