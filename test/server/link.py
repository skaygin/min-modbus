# PlatformIO build script of the server environment: Winsock has to be named on Windows.
import sys

Import("env")  # noqa: F821 (given by PlatformIO)

if sys.platform == "win32":
    env.Append(LIBS=["ws2_32"])  # noqa: F821
