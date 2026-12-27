@echo off
setlocal
set KIT=third_party\curl

gcc -Os -s -Wall -Wextra -DCURL_STATICLIB -finput-charset=UTF-8 -fexec-charset=UTF-8 ^
  -I"%KIT%\include" -o fetch_api_text.exe main.c ^
  "%KIT%\lib\libcurl.a" ^
  "%KIT%\lib\libssl.a" ^
  "%KIT%\lib\libcrypto.a" ^
  "%KIT%\lib\libnghttp2.a" ^
  "%KIT%\lib\libnghttp3.a" ^
  "%KIT%\lib\libngtcp2.a" ^
  "%KIT%\lib\libngtcp2_crypto_libressl.a" ^
  "%KIT%\lib\libpsl.a" ^
  "%KIT%\lib\libssh2.a" ^
  "%KIT%\lib\libz.a" ^
  "%KIT%\lib\libzstd.a" ^
  "%KIT%\lib\libbrotlidec.a" ^
  "%KIT%\lib\libbrotlicommon.a" ^
  -lws2_32 -lcrypt32 -lbcrypt -ladvapi32 -luser32 -lwldap32 -lole32 -lwinmm -lsecur32 -liphlpapi
if errorlevel 1 exit /b 1
echo Build OK: fetch_api_text.exe
