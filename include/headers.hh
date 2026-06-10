#pragma once

#include <pthread.h>
#include <cstddef>
#include <cstring>
#include <iostream>
#include <vector>
#include "globals.cc"
#include "shm.hh"
#include "vm.hh"
#include "cache.hh"
#include <algorithm>
#include <unistd.h>

#include <fcntl.h>
#include <stdexcept>
