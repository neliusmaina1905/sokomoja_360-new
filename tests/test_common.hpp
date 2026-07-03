#pragma once
#include <iostream>
#include <stdexcept>
#include <string>

#define CHECK_TRUE(cond) do { if (!(cond)) { std::cerr << "CHECK_TRUE failed at " << __FILE__ << ":" << __LINE__ << " -> " #cond "\n"; return 1; } } while(false)
#define CHECK_EQ(a,b) do { auto av=(a); auto bv=(b); if (!(av == bv)) { std::cerr << "CHECK_EQ failed at " << __FILE__ << ":" << __LINE__ << " -> " #a " != " #b << " [" << av << " vs " << bv << "]\n"; return 1; } } while(false)
#define CHECK_NE(a,b) do { auto av=(a); auto bv=(b); if (av == bv) { std::cerr << "CHECK_NE failed at " << __FILE__ << ":" << __LINE__ << " -> equal\n"; return 1; } } while(false)
