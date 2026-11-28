#!/usr/bin/env python3
import pathlib, subprocess
root = pathlib.Path(__file__).parents[1]
probe = pathlib.Path('/tmp/library_parser_probe.cpp')
probe.write_text(r'''
#include "common/protocol.hpp"
#include <cassert>
using namespace library;
int main() {
  assert(parse_request("register_user alice").valid);
  assert(parse_request("lend_book 1 x").valid);
  assert(!parse_request("lend_book 0 x").valid);
  assert(parse_command("Sleep 0.25").seconds == .25);
  assert(parse_command(" # comment").skip);
  bool threw=false; try { parse_command("Sleep nan"); } catch (...) { threw=true; } assert(threw);
}
''')
build = pathlib.Path('/tmp/library_parser_probe')
subprocess.run(['g++','-std=c++17','-I',str(root/'include'),str(probe),str(root/'src/common/protocol.cpp'),'-o',str(build)],check=True)
subprocess.run([str(build)],check=True)
print('parser unit checks: PASS')
