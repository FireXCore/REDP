#include "redp_instrumented.cpp"
#include <iostream>
#include <iomanip>
#include <chrono>
#include <cmath>
int main(){
 uint64_t maxq=0,total=0; long double sum=0; uint64_t checks=0;
 for(int v=0;v<16;++v){Key key{};key.fill(0x51);std::string name="audit-synthetic-"+std::to_string(v);auto a=std::make_shared<Plan>(33334,key,name);auto b=std::make_shared<Plan>(a,33333,10000,key,name,1,true);auto c=std::make_shared<Plan>(b,33333,40000,key,name,2,true);
 for(uint32_t i=0;i<c->n;++i){auto x=c->at(i);if(c->rank(x)!=i)return 1;++checks;}
 // Ensure full traversal of both merge trees, including frozen ranks.
 for(uint32_t i=0;i<b->n;++i){if(b->rank(b->at(i))!=i)return 2;}
 for(auto p:{b,c}){uint64_t q=p->rng->audit_blocks;maxq=std::max(maxq,q);total+=q;sum+=(long double)q*(q-1)/std::ldexp(1.0L,129);}
 if(v==0)std::cout<<"cache_bytes_two_merges="<<(b->cache.size()+c->cache.size())*sizeof(uint32_t)<<"\n";
 }
 std::cout<<"contexts=16 merge_keys=32 inverse_checks="<<checks<<" total_distinct_aes_blocks="<<total<<" max_blocks_per_merge="<<maxq<<" observed_workload_switch_term="<<std::scientific<<std::setprecision(10)<<sum<<"\n";
 // A frozen-prefix property is intrinsic to the mathematical definition.
 Key k{};k.fill(0x52);auto a=std::make_shared<Plan>(33334,k,"prefix-check");auto b=std::make_shared<Plan>(a,33333,10000,k,"prefix-check",1,true);uint32_t count=0;for(uint32_t i=0;i<10000;++i)if(b->at(i)<33334)++count;std::cout<<"frozen_old_domain_count="<<count<<" of 10000\n";
}
