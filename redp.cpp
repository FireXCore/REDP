// REDP research implementation. ALF reference code is vendored unmodified.
// Exact urn sampling under an ideal random stream; AES counter blocks in practice.
#include "vendor/alf/alf.h"
#undef shuffle
#undef combine
#include <openssl/evp.h>
#include <openssl/hmac.h>
#include <array>
#include <vector>
#include <memory>
#include <stdexcept>
#include <string>
#include <algorithm>
#include <limits>
#include <cstdint>
#include <cstring>
#include <cstdlib>
using Key=std::array<uint8_t,32>;
static void be64(std::vector<uint8_t>& v,uint64_t x){for(int j=7;j>=0;--j)v.push_back(uint8_t(x>>(8*j)));}
static Key mac(const uint8_t* k,size_t n,const uint8_t* data,size_t len){Key out{}; unsigned s=0;if(!HMAC(EVP_sha256(),k,int(n),data,len,out.data(),&s)||s!=32)throw std::runtime_error("HMAC failed");return out;}
static Key derive(const Key& root,const std::string& vendor,const std::string& label,uint64_t generation,uint64_t offset,uint64_t n,uint64_t frozen){
 const std::string salt="REDP-v1/HKDF-SHA256"; auto prk=mac((const uint8_t*)salt.data(),salt.size(),root.data(),root.size());
 std::vector<uint8_t> info;be64(info,vendor.size());info.insert(info.end(),vendor.begin(),vendor.end());be64(info,label.size());info.insert(info.end(),label.begin(),label.end());be64(info,generation);be64(info,offset);be64(info,n);be64(info,frozen);info.push_back(1);return mac(prk.data(),prk.size(),info.data(),info.size());
}
struct AESStream {
 EVP_CIPHER_CTX* ctx=EVP_CIPHER_CTX_new();
 explicit AESStream(const Key& k){if(!ctx)throw std::runtime_error("EVP allocation");if(!EVP_EncryptInit_ex(ctx,EVP_aes_256_ecb(),nullptr,k.data(),nullptr)||!EVP_CIPHER_CTX_set_padding(ctx,0)){EVP_CIPHER_CTX_free(ctx);ctx=nullptr;throw std::runtime_error("AES init");}}
 ~AESStream(){EVP_CIPHER_CTX_free(ctx);} AESStream(const AESStream&)=delete;
 void block(uint64_t path,uint64_t counter,uint8_t out[16]){uint8_t in[16];for(int i=0;i<8;i++){in[i]=uint8_t(path>>(56-8*i));in[i+8]=uint8_t(counter>>(56-8*i));}int n=0;if(!EVP_EncryptUpdate(ctx,out,&n,in,16)||n!=16)throw std::runtime_error("AES block");}
};
struct Draw {
 AESStream& aes;uint64_t path,counter=0;uint8_t buf[16];unsigned cursor=16;
 uint32_t next(){if(cursor==16){if(counter==UINT64_MAX)throw std::overflow_error("stream exhausted");aes.block(path,counter++,buf);cursor=0;}uint32_t x=0;for(int i=0;i<4;i++)x=(x<<8)|buf[cursor++];return x;}
 uint32_t below(uint32_t n){if(!n)throw std::logic_error("empty range");const uint64_t limit=(uint64_t(1)<<32)/n*n;uint32_t x;do{x=next();}while(x>=limit);return x%n;}
};
struct Leaf {
 uint32_t n,offset; ALF enc{},dec{};
 Leaf(uint32_t size,uint32_t start,Key k):n(size),offset(start){if(n<32769)throw std::invalid_argument("ALF leaf size must be >= 32769");enc.EngineInit(uint64_t(n-1));dec.EngineInit(uint64_t(n-1));uint8_t key[16],tweak[16];memcpy(key,k.data(),16);memcpy(tweak,k.data()+16,16);constexpr uint64_t app=0x524544502d563100ULL;enc.KeyInit(key,app);dec.KeyInit(key,app);enc.TweakInit(tweak);dec.TweakInit(tweak);dec.PrepareDecrypt();}
 uint32_t at(uint32_t i){if(i>=n)throw std::out_of_range("leaf rank");auto x=enc.Encrypt(uint64_t(i));if(x>=n)throw std::runtime_error("ALF range");return offset+uint32_t(x);}
 uint32_t rank(uint32_t x){if(x<offset||x-offset>=n)throw std::out_of_range("leaf value");auto i=dec.Decrypt(uint64_t(x-offset));if(i>=n)throw std::runtime_error("ALF inverse range");return uint32_t(i);}
};
struct Plan {
 uint32_t n,frozen=0;std::shared_ptr<Plan> old;Leaf leaf;std::unique_ptr<AESStream> rng;std::vector<uint32_t> cache;
 Plan(uint32_t size,const Key& root,const std::string& vendor):n(size),leaf(size,0,derive(root,vendor,"alf",0,0,size,0)){}
 Plan(std::shared_ptr<Plan> prev,uint32_t size,uint32_t issued,const Key& root,const std::string& vendor,uint64_t gen,bool cached):n(prev->n+size),frozen(issued),old(prev),leaf(size,prev->n,derive(root,vendor,"alf",gen,prev->n,size,issued)),rng(new AESStream(derive(root,vendor,"merge",gen,prev->n,size,issued))){if(issued>prev->n||uint64_t(prev->n)+size>UINT32_MAX||!gen)throw std::invalid_argument("growth");if(cached){uint64_t cap=1;while(cap<n-frozen)cap*=2;cache.assign(cap*2,UINT32_MAX);}}
 uint32_t split(uint32_t a,uint32_t b,uint64_t path){uint32_t left=(a+b)/2;if(!a)return 0;if(!b)return left;if(!cache.empty()&&cache.at(path)!=UINT32_MAX)return cache[path];Draw d{*rng,path};uint32_t al=0;for(uint32_t i=0;i<left;i++){if(!a)break;if(!b){al+=left-i;break;}if(d.below(a+b)<a){--a;++al;}else --b;}if(!cache.empty())cache[path]=al;return al;}
 uint32_t at(uint32_t i){if(i>=n)throw std::out_of_range("rank");if(!old)return leaf.at(i);if(i<frozen)return old->at(i);uint32_t k=i-frozen,a=old->n-frozen,b=leaf.n,oa=0,ob=0;uint64_t p=1;while(a&&b){uint32_t al=split(a,b,p),bl=(a+b)/2-al;if(k<al+bl){a=al;b=bl;p*=2;}else{k-=al+bl;oa+=al;ob+=bl;a-=al;b-=bl;p=p*2+1;}}return a?old->at(frozen+oa+k):leaf.at(ob+k);}
 uint32_t rank(uint32_t x){if(x>=n)throw std::out_of_range("value");if(!old)return leaf.rank(x);bool fresh=x>=leaf.offset;uint32_t i=fresh?leaf.rank(x):old->rank(x);if(!fresh){if(i<frozen)return i;i-=frozen;}uint32_t a=old->n-frozen,b=leaf.n,pos=0;uint64_t p=1;while(a&&b){uint32_t al=split(a,b,p),bl=(a+b)/2-al;uint32_t count=fresh?bl:al;if(i<count){a=al;b=bl;p*=2;}else{i-=count;pos+=al+bl;a-=al;b-=bl;p=p*2+1;}}return frozen+pos+i;}
};
// The adapter copies root/vendor, binds them to the whole plan and permits no cross-context growth.
struct Handle {Key root;std::string vendor;uint64_t generation;std::shared_ptr<Plan> p;};
static thread_local std::string err;
extern "C" {
const char* redp_error(){return err.c_str();}
void* redp_initial(const uint8_t* root,const char* vendor,size_t len,uint32_t n){try{if(!root||!vendor||!len)throw std::invalid_argument("context");Key k;memcpy(k.data(),root,32);std::string v(vendor,len);return new Handle{k,v,0,std::make_shared<Plan>(n,k,v)};}catch(const std::exception& e){err=e.what();return nullptr;}}
void* redp_expand(void* handle,uint32_t size,uint32_t issued,int cached){try{auto& h=*static_cast<Handle*>(handle);if(issued>h.p->n||uint64_t(h.p->n)+size>UINT32_MAX||(h.p->old&&issued<h.p->frozen))throw std::invalid_argument("invalid growth");return new Handle{h.root,h.vendor,h.generation+1,std::make_shared<Plan>(h.p,size,issued,h.root,h.vendor,h.generation+1,cached!=0)};}catch(const std::exception& e){err=e.what();return nullptr;}}
int redp_at(void* handle,uint32_t i,uint32_t* out){try{*out=static_cast<Handle*>(handle)->p->at(i);return 0;}catch(const std::exception& e){err=e.what();return -1;}}
int redp_rank(void* handle,uint32_t x,uint32_t* out){try{*out=static_cast<Handle*>(handle)->p->rank(x);return 0;}catch(const std::exception& e){err=e.what();return -1;}}
void redp_free(void* p){delete static_cast<Handle*>(p);}
}
