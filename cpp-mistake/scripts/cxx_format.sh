#!/bin/sh
# 用 clang 14 + libc++ 14 編譯有 std::format 的範例。
# libc++ 14 的 <format> 預設被 _LIBCPP_HAS_NO_INCOMPLETE_FORMAT 關掉，而且 libc++.so 少了
# std::format_error 的 vtable／typeinfo：這裡在暫存目錄做一份去掉那行的 __config_site、
# 補一個 format_error 解構子的 shim，再連結。只給筆記實測用，不是正式工具鏈。
# 用法：scripts/cxx_format.sh foo.cpp -o foo [其他 clang 參數]
set -e
V1=/usr/lib/llvm-14/include/c++/v1
W=${TMPDIR:-/tmp}/cxx_format.$(id -u)
mkdir -p "$W/inc" "$W/lib"
grep -v 'INCOMPLETE_FORMAT' "$V1/__config_site" > "$W/inc/__config_site"
ln -sf /usr/lib/x86_64-linux-gnu/libc++abi.so.1 "$W/lib/libc++abi.so"
printf '#include <format>\nnamespace std { inline namespace __1 { format_error::~format_error() noexcept = default; } }\n' > "$W/shim.cpp"
exec clang++ -std=c++20 -stdlib=libc++ -isystem "$W/inc" -L"$W/lib" "$@" "$W/shim.cpp"
