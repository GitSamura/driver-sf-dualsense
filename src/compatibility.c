/* Native observers require the validated executable code/data layout.
   Resource, signature and packaging changes alone need not block the mod. */
#include "compatibility.h"
#include <windows.h>
#include <bcrypt.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    const char *name;
    DWORD rva, vsize, raw, size, flags;
    const char *digest;
} KnownSection;
static const KnownSection known[] = {
    {".text",  0x1000,    0x9c7171, 0x400,    0x9c7200, 0x60000020, "9C9BB34D2D4FCEEED015E99D196E1E5426D9A5019684F663AEAD4DCCF371D798"},
    {".rdata", 0x9c9000,  0x13795b, 0x9c7600, 0x137a00, 0x40000040, "D1A8523591896645C817A53FE3D9A15609D0B5221E663318F0D9FA62ADA2E92A"},
    {".data",  0xb01000,  0xe750d8, 0xaff000, 0xe6400,  0xc0000040, "714DFFF795E15A4C2C3B21901789E351CBEA91F3C37209759D9CBE29E91547E9"},
    {".tls",   0x1977000, 0xe5,     0xbe5400, 0x200,    0xc0000040, "076A27C79E5ACE2A3D47F9DD2E83E4FF6EA8872B3C2218F66C92B89B55F36560"}
};
static int hash_matches(FILE *f, const KnownSection *s) {
    BCRYPT_ALG_HANDLE alg=NULL;
    BCRYPT_HASH_HANDLE hash=NULL;
    unsigned char buffer[16384], digest[32];
    unsigned char *object=NULL;
    DWORD object_len=0, size=0, left=s->size;
    int ok=0;
    if(fseek(f,(long)s->raw,SEEK_SET)!=0) return 0;
    if(BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,NULL,0)<0) goto done;
    if(BCryptGetProperty(alg,BCRYPT_OBJECT_LENGTH,(PUCHAR)&object_len,sizeof(object_len),&size,0)<0||!object_len) goto done;
    object=HeapAlloc(GetProcessHeap(),0,object_len);
    if(!object||BCryptCreateHash(alg,&hash,object,object_len,NULL,0,0)<0) goto done;
    while(left) {
        DWORD n=left>sizeof(buffer)?(DWORD)sizeof(buffer):left;
        if(fread(buffer,1,n,f)!=n||BCryptHashData(hash,buffer,n,0)<0) goto done;
        left-=n;
    }
    if(BCryptFinishHash(hash,digest,sizeof(digest),0)<0) goto done;
    char hex[65];
    const char *digits="0123456789ABCDEF";
    for(unsigned i=0;i<32;i++){hex[i*2]=digits[digest[i]>>4];hex[i*2+1]=digits[digest[i]&15];}
    hex[64]=0;
    ok=!strcmp(hex,s->digest);
done:
    if(hash) BCryptDestroyHash(hash);
    if(object) HeapFree(GetProcessHeap(),0,object);
    if(alg) BCryptCloseAlgorithmProvider(alg,0);
    return ok;
}
int driver_core_verified(const wchar_t *path) {
    FILE *f=_wfopen(path,L"rb");
    if(!f) return 0;
    IMAGE_DOS_HEADER dos;
    IMAGE_NT_HEADERS32 nt;
    IMAGE_SECTION_HEADER sections[5];
    int ok=0;
    if(fread(&dos,sizeof(dos),1,f)!=1||dos.e_magic!=IMAGE_DOS_SIGNATURE||dos.e_lfanew<64||dos.e_lfanew>4096) goto done;
    if(fseek(f,dos.e_lfanew,SEEK_SET)!=0||fread(&nt,sizeof(nt),1,f)!=1) goto done;
    if(nt.Signature!=IMAGE_NT_SIGNATURE||nt.FileHeader.Machine!=IMAGE_FILE_MACHINE_I386||
       nt.FileHeader.NumberOfSections!=5||nt.FileHeader.SizeOfOptionalHeader!=sizeof(IMAGE_OPTIONAL_HEADER32)||
       nt.OptionalHeader.Magic!=IMAGE_NT_OPTIONAL_HDR32_MAGIC||nt.OptionalHeader.ImageBase!=0x400000||
       nt.OptionalHeader.SizeOfImage!=0x19c0000||nt.OptionalHeader.AddressOfEntryPoint!=0x82fbd0) goto done;
    if(fread(sections,sizeof(sections),1,f)!=1) goto done;
    for(unsigned i=0;i<sizeof(known)/sizeof(known[0]);i++){
        const KnownSection *k=&known[i];
        const IMAGE_SECTION_HEADER *s=&sections[i];
        if(memcmp(s->Name,k->name,strlen(k->name)+1)||s->VirtualAddress!=k->rva||s->Misc.VirtualSize!=k->vsize||
           s->PointerToRawData!=k->raw||s->SizeOfRawData!=k->size||s->Characteristics!=k->flags||!hash_matches(f,k)) goto done;
    }
    if(memcmp(sections[4].Name,".rsrc",6)||sections[4].VirtualAddress!=0x1978000||
       (sections[4].Characteristics&IMAGE_SCN_MEM_EXECUTE)) goto done;
    ok=1;
done:
    fclose(f);
    return ok;
}
int driver_host_verified(void){
    wchar_t path[32768];
    DWORD n=GetModuleFileNameW(NULL,path,(DWORD)(sizeof(path)/sizeof(path[0])));
    return n&&n<sizeof(path)/sizeof(path[0])&&driver_core_verified(path);
}