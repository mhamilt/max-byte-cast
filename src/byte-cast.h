//
//  byte-cast.h
//  max-external
//
//  Created by mhamilt7 on 04/07/2021.
//

#ifndef byte_cast_h
#define byte_cast_h

#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include "ext.h"
#include "ext_obex.h"
#include "buffer.h"
//------------------------------------------------------------------------------
#define MaxSymbolLength 400
//------------------------------------------------------------------------------
/// @brief Convert a list of atoms into a symbol.
/// @param argc Number of atoms in the input list.
/// @param argv Pointer to the input atom array.
/// @return Symbol constructed from the input atoms.
t_symbol* bytesToSymbol(short argc, t_atom* argv);

//------------------------------------------------------------------------------
/// @brief Decode a list of byte atoms into a signed 64-bit integer.
/// @param argc Number of input bytes. The number of bytes used is rounded
///             down to the closest supported power of two; excess bytes are discarded.
/// @param argv Pointer to the input atom array containing byte values.
/// @param littleEndian Byte order: true for little-endian, false for big-endian.
/// @return Decoded signed 64-bit integer.
int64_t bytesToInt(short argc, t_atom* argv, bool littleEndian);

//------------------------------------------------------------------------------
/// @brief Decode a list of byte atoms into an unsigned 64-bit integer.
/// @param argc Number of input bytes. The number of bytes used is rounded
///             down to the closest supported power of two; excess bytes are discarded.
/// @param argv Pointer to the input atom array containing byte values.
/// @param littleEndian Byte order: true for little-endian, false for big-endian.
/// @return Decoded unsigned 64-bit integer.
uint64_t bytesToUInt(short argc, t_atom* argv, bool littleEndian);

//------------------------------------------------------------------------------
/// @brief Decode a list of byte atoms into a 32-bit floating-point value.
/// @param argc Number of input bytes.
/// @param argv Pointer to the input atom array containing byte values.
/// @param littleEndian Byte order: true for little-endian, false for big-endian.
/// @return Decoded floating-point value.
float bytesToFloat(short argc, t_atom* argv, bool littleEndian);

//------------------------------------------------------------------------------
/// @brief Decode a list of byte atoms into a 64-bit floating-point value.
/// @param argc Number of input bytes.
/// @param argv Pointer to the input atom array containing byte values.
/// @param littleEndian Byte order: true for little-endian, false for big-endian.
/// @return Decoded double-precision floating-point value.
double bytesToDouble(short argc, t_atom* argv, bool littleEndian);

//------------------------------------------------------------------------------
/// @brief Encode a signed integer into an array of 8 byte atoms.
/// @param longVal Signed integer value to encode.
/// @param byteAtoms Pointer to an array of 8 atoms that will receive the bytes.
/// @param isLittleEndian Output byte order: true for little-endian,
///                       false for big-endian.
void intToByteAtoms(long longVal, t_atom (*byteAtoms)[8], bool isLittleEndian);

//------------------------------------------------------------------------------
/// @brief Encode a double-precision floating-point value into an array of 8 byte atoms.
/// @param floatVal Double-precision floating-point value to encode.
/// @param byteAtoms Pointer to an array of 8 atoms that will receive the bytes.
/// @param isLittleEndian Output byte order: true for little-endian,
///                       false for big-endian.
void floatToByteAtoms(double floatVal, t_atom (*byteAtoms)[8], bool isLittleEndian);

//------------------------------------------------------------------------------
#endif /* byte_cast_h */
