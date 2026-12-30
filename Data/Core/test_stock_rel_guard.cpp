#include "dsp/stock_rel_guard.hpp"
#include <cassert>
#include <iostream>
int main(int argc,char**argv){assert(argc==3);assert(StockRel::neutral(argv[1]));assert(!StockRel::neutral(argv[2]));std::cout<<"PASS: neutral REL guard rejects legacy profile\n";}
