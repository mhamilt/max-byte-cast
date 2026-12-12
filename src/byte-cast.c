//
//  byte-cast.c
//  max-external
//
//  Created by mhamilt7 on 04/07/2021.
//

#include "byte-cast.h"
//------------------------------------------------------------------------------
t_symbol* bytesToSymbol(short argc, t_atom* argv)
{
    char text[MaxSymbolLength];
    
    int length = (argc >= MaxSymbolLength) ? MaxSymbolLength-1 : argc;
    
    for (int i = 0; i < length; i++)
    {
        t_atom* ap = &argv[i];
        switch (atom_gettype(ap))
        {
            case A_LONG:
                if((atom_getlong (ap) & 0xFF) > 31 && (atom_getlong (ap) & 0xFF) < 127)
                {
                    text[i] = (char)(atom_getlong (ap) & 0xFF);
                    break;
                }
            case A_FLOAT:
            case A_SYM:
            default:
                text[i] = ' ';
                break;
        }
        
    }
    text[length] =  '\0';
    
    return gensym(text);
}
//------------------------------------------------------------------------------
int64_t  bytesToInt    (short argc, t_atom* argv, bool littleEndian)
{
    uint8_t bytes[8];
    int64_t outputValue;
    
    if (argc != 2 && argc != 4 && argc != 8)
        return 0;
    
    short numBytes = argc;
    
    if (littleEndian)
    {
        for (int i = 0; i < numBytes; ++i)
            bytes[i] =  (uint8_t)(atom_getlong (argv + i) & 0xFF);
    }
    else
    {
        for (int i = 0; i < numBytes; ++i)
            bytes[i] =  (uint8_t)(atom_getlong (argv + (argc - 1) - i) & 0xFF);
    }
    
    switch (numBytes)
    {
        case 2:
        {
            int16_t value;
            memcpy(&value, bytes, sizeof(value));
            outputValue = value;
            break;
        }
        case 4:
        {
            int32_t value;
            memcpy(&value, bytes, sizeof(value));
            outputValue = value;
            break;
        }
        case 8:
        {
            memcpy(&outputValue, bytes, sizeof(outputValue));
            break;
        }
    }
    
    return outputValue;
}
//------------------------------------------------------------------------------
uint64_t  bytesToUInt    (short argc, t_atom* argv, bool littleEndian)
{
    uint8_t bytes[8];
    uint64_t outputValue;
    
    if (argc != 2 && argc != 4 && argc != 8)
        return 0;
    
    short numBytes = argc;
    
    if (littleEndian)
    {
        for (int i = 0; i < numBytes; ++i)
            bytes[i] =  (uint8_t)(atom_getlong (argv + i) & 0xFF);
    }
    else
    {
        for (int i = 0; i < numBytes; ++i)
            bytes[i] =  (uint8_t)(atom_getlong (argv + (argc - 1) - i) & 0xFF);
    }
    
    
    switch (numBytes)
    {
        case 2:
        {
            uint16_t value;
            memcpy(&value, bytes, sizeof(value));
            outputValue = value;
            break;
        }
        case 4:
        {
            uint32_t value;
            memcpy(&value, bytes, sizeof(value));
            outputValue = value;
            break;
        }
        case 8:
        {
            memcpy(&outputValue, bytes, sizeof(outputValue));
            break;
        }
    }
    
    return outputValue;
}
//------------------------------------------------------------------------------
float bytesToFloat  (short argc, t_atom* argv, bool littleEndian)
{
    uint8_t bytes[4];
    
    if (argc < 4 || argv == NULL)
            return 0.0f;
    
    if(littleEndian)
    {
        for (int i = 0 ; i < 4; ++i) // little endian
            bytes[i] = (atom_getlong (argv + i) & 0xFF);
    }
    else
    {
        for (int i = 0 ; i < 4; ++i)
            bytes[i] = (atom_getlong (argv + (argc - 1) - i) & 0xFF);
    }
    float value;
    memcpy(&value, bytes, sizeof(value));
    return value;
}

//------------------------------------------------------------------------------
double bytesToDouble  (short argc, t_atom* argv, bool littleEndian)
{
    uint8_t bytes[8];
    
    if (argc < 8 || argv == NULL)
            return 0.0;
    
    if(littleEndian)
    {
        for (int i = 0 ; i < 8; ++i) // little endian
            bytes[i] = (atom_getlong (argv + i) & 0xFF);
    }
    else
    {
        for (int i = 0 ; i < 8; ++i)
            bytes[i] = (atom_getlong (argv + (argc - 1) - i) & 0xFF);
    }
    
    double value;
    memcpy(&value, bytes, sizeof(value));
    return value;
}
//------------------------------------------------------------------------------
void intToByteAtoms(long longVal, t_atom (*byteAtoms)[8], bool isLittleEndian)
{
    uint64_t bytes;
    memcpy(&bytes, &longVal, sizeof(bytes));
    for (int i = 0; i < 8; i++) {
        int shift = ((isLittleEndian) ? (i * 8) : (7 - i) * 8);
        long byteVal = (bytes >> shift) & 0xFF;
        atom_setlong(&((*byteAtoms)[i]), byteVal);
    }
}
//------------------------------------------------------------------------------
void floatToByteAtoms(double floatVal, t_atom (*byteAtoms)[8], bool isLittleEndian)
{
    uint64_t bytes;
    memcpy(&bytes, &floatVal, sizeof(bytes));
    for (int i = 0; i < 8; i++) {
        int shift = ((isLittleEndian) ? (i * 8) : (7 - i) * 8);
        long byteVal = (bytes >> shift) & 0xFF;
        atom_setlong(&((*byteAtoms)[i]), byteVal);
    }
}
