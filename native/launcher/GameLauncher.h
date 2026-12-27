#pragma once
#include <string>
namespace GameLauncher {
// Inspects a selected file and prepares a bounded plain ELF image when supported.
// It deliberately does not execute guest instructions or unwrap protected content.
std::string prepareFileDescriptor(int fd);
}
