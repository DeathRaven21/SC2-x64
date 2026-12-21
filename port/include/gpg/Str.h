// gpg string helpers: literal 64-bit port of exe 0xb80240 .. 0xb81020 (first part; the tokenizer, replace and
// word-boundary functions of the same block follow). The exe has no names for these; names are descriptive.
// Each comment gives the original address and how the 32-bit function took its arguments.
#pragma once
#include <cstdarg>
#include <string>
#include <vector>

namespace gpg {

// 0xb80240 (eax = text, stack = out): decodes one UTF-8 character to 16 bits, returns the position after it.
const char* STR_DecodeUtf8Char(const char* text, wchar_t* out);
// 0xb802d0 (cx = character, edx = limit or null, stack = dest): writes 1..3 bytes; returns dest unchanged if they
// do not fit below limit.
char* STR_EncodeUtf8Char(wchar_t c, char* limit, char* dest);
// 0xb80390 (ecx = text): number of characters.
int STR_Utf8Len(const char* text);
// 0xb803c0 (ecx = wide text, stack = result)
std::string STR_WideToUtf8(const wchar_t* text);
// 0xb80460 (stack = result, text)
std::wstring STR_Utf8ToWide(const char* text);
// 0xb80570 (edi = result, ecx = count, stack = text, start): characters [start, start+count).
std::string STR_Utf8SubString(const char* text, int start, int count);
// 0xb80600 (stack = text, characters): byte offset of the given character index.
int STR_Utf8ByteOffset(const char* text, int characters);
// 0xb80640 (esi = result, stack = format, ...) and 0xb80670 (stack = result, &format, va_list)
std::string STR_Printf(const char* format, ...);
std::string STR_VPrintf(const char* format, va_list args);
// 0xb80960 (stack = result, text): without leading and trailing space, tab, CR, LF. Null gives "".
std::string STR_Trim(const char* text);
// 0xb80a60 (stack = text): hexadecimal digits up to the first other character.
int STR_Xtoi(const char* text);
// 0xb80ac0 (stack = text): "0x.." as hexadecimal, anything else as decimal; null gives 0.
int STR_Atoi(const char* text);
// 0xb80b00 / 0xb80bd0 (stack = result, text): a-z / A-Z only.
std::string STR_ToUpper(const char* text);
std::string STR_ToLower(const char* text);
// 0xb80ca0 / 0xb80d50 (stack = text, suffix): false when the suffix is as long as the text.
bool STR_EndsWith(const char* text, const char* suffix);
bool STR_EndsWithNoCase(const char* text, const char* suffix);
// 0xb80de0 (stack = text): [A-Za-z_][A-Za-z0-9_]*
bool STR_IsIdentifier(const char* text);
// 0xb80e30 (stack = &text, edi = &pattern): one run of a '*' / '?' pattern up to the next '*'.
// Returns 1 both ended, 4 pattern ended first, 3 text ended first, 0 mismatch, 2 reached a '*' (positions stored).
int STR_WildStep(const char** text, const char** pattern);
// 0xb80eb0 (stack = text, pattern): 1 when the whole text matches.
int STR_WildMatch(const char* text, const char* pattern);
// 0xb81020 (esi = result, stack = text, ch): the text without its last character when ch is 0 or equals it.
std::string STR_ChopLast(const char* text, char ch);

// 0xb807b0 (stack = &cursor, delimiters, &token): next run of characters that are not delimiters. Returns false
// (token emptied, cursor set to null) when only delimiters are left.
bool STR_GetToken(const char** cursor, const char* delimiters, std::string* token);
// 0xb808c0 (stack = text, esi = delimiters, edi = &out): appends every token to out.
void STR_GetTokens(const char* text, const char* delimiters, std::vector<std::string>* out);
// 0xb80f90 (eax = &text, stack = find, replacement): replaces every occurrence, returns how many.
int STR_Replace(std::string* text, const char* find, const char* replacement);
// 0x152b2f8, set to these four characters by the start-up function 0x1090050: space, LF, tab, CR.
extern const std::string kWordSeparators;
// 0xb810a0 (esi = result): a copy of kWordSeparators.
std::string STR_GetWordSeparators();
// 0xb810d0 / 0xb811c0 (eax = &text, stack = character index): character index of the start of the previous / next
// word (what Ctrl+Left / Ctrl+Right do in an edit box).
int STR_PrevWord(const std::string& text, int index);
int STR_NextWord(const std::string& text, int index);

} // namespace gpg
