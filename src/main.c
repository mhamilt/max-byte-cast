/*
 Byte-cast: casting data in max msp
 
 Define Functionality:
 
 If argc == 1:
 if argv[0] == 's' then greedily spit out a symbol
 outside of that, use standard printf fmt for data
 If argc > 1:
 h     16-bit int
 hu    16-bit uint
 i/d   32-bit int
 u     32-bit uint
 l/ld  64-bit int
 lu    64-bit uint
 f     32-bit float
 lf    64-bit float (double)
 c     8-bit character
 s     string until \0
 sxxx  string where xxx is the number of characters
 
 Modifiers:
 u   unsigned      (prepend)
 >   Big endian    (append)
 <   Little endian (append)
 
 (e.g. hu< unsigned 16-bit int little endian)
 
 */
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "ext.h"
#include "ext_obex.h"
#include "buffer.h"
#include "byte-cast.h"
//------------------------------------------------------------------------------
#define MaxOutputAtoms 100
//------------------------------------------------------------------------------
/// void* to the complete new Max External class so that it can be used in the class methods
/// This will be set to t_class* in the main function
/// @code t_class* c = class_new(...);
/// myExternClass = c;
void* myExternClass;

///
typedef enum _AtomDataType
{
    BYTE_OUT,
    INT16_OUT,
    UINT16_OUT,
    INT32_OUT,
    UINT32_OUT,
    INT64_OUT,
    UINT64_OUT,
    FLOAT_OUT,
    DOUBLE_OUT,
    CHAR_OUT,
    STRING_OUT,
    INVALID_OUT,
    UNKNOWN_OUT
}AtomDataType;

typedef struct _FormatDescriptor
{
    AtomDataType type;
    long stringLength;
    bool littleEndian;
} FormatDescriptor;

//------------------------------------------------------------------------------
/** @struct
 The MaxMSP object
 */
typedef struct _MaxExternalObject
{
    t_object  x_obj;
    t_symbol* x_arrayname;
    t_atom* outputList;
    size_t outputListSize; /// Number of atoms in the output list
    bool byteOutputLittleEndian;
    void*  outlet;
    FormatDescriptor* outputListElementFormats;
} MaxExternalObject;

bool validateFormats(FormatDescriptor* listAtomFormats, long argc, t_atom *argv);
bool parseFormat(FormatDescriptor* x, const char* format);
//------------------------------------------------------------------------------
/// External Object Constructor: use this to setup any variables / properties of your DSP Struct or MaxExternalObject
/// Arguement list should be as long as the list of type arguments passed in the class_new call below.
/// @param arg1 first argument to object: should match type given in class_new(...)
/// @returns a void* to an instance of the MaxExternalObject
void* myExternalConstructor(t_symbol *s, long argc, t_atom *argv)
{
    if (!argc) {
        return NULL;
    }
    
    FormatDescriptor* listAtomFormats = malloc(argc*sizeof(FormatDescriptor));
    
    if(!validateFormats(listAtomFormats, argc, argv))
    {
        free(listAtomFormats);
        return NULL;
    }
        
    //--------------------------------------------------------------------------
    MaxExternalObject* maxObjectPtr = (MaxExternalObject*)object_alloc(myExternClass);
    //--------------------------------------------------------------------------
    intin(maxObjectPtr, 1);
    maxObjectPtr->outlet = listout(maxObjectPtr);
    //--------------------------------------------------------------------------
    maxObjectPtr->outputList = NULL;
    maxObjectPtr->outputListSize = argc;
    maxObjectPtr->outputListElementFormats = listAtomFormats;
    maxObjectPtr->byteOutputLittleEndian = false;
    
    if (argc == 1 && listAtomFormats[0].type == BYTE_OUT)
        maxObjectPtr->byteOutputLittleEndian = listAtomFormats[0].littleEndian;
    //--------------------------------------------------------------------------
    long numAllocatedAtoms;
    char memoryWasAllocated;
    //--------------------------------------------------------------------------
    
    atom_alloc_array(maxObjectPtr->outputListSize,
                     &numAllocatedAtoms,
                     &(maxObjectPtr->outputList),
                     &memoryWasAllocated);
    
    if (!maxObjectPtr->outputList)
    {
        object_error((t_object*)maxObjectPtr, "Failed to allocate atom array");
    }
    //--------------------------------------------------------------------------
    return maxObjectPtr;
}

//------------------------------------------------------------------------------
/// @brief what happens when the object is deleted
void myExternDestructor(MaxExternalObject* maxObjectPtr)
{
    if (maxObjectPtr->outputList)
    {
        sysmem_freeptr(maxObjectPtr->outputList);
        maxObjectPtr->outputList = NULL;
    }
    
    if (maxObjectPtr->outputListElementFormats)
    {
        free(maxObjectPtr->outputListElementFormats);
        maxObjectPtr->outputListElementFormats = NULL;
    }
}

//------------------------------------------------------------------------------

/// @brief This is the function called by MAX/MSP when the cursor is over an inlet or
/// outlet.
/// @param maxObjectPtr object pointer
/// @param box still don't know what this is
/// @param message either inlet  1 or outlet 2
/// @param arg inlet / outlet index
/// @param dstString pointer to destination: limited to 60 chars.
void inletAssistant(MaxExternalObject* maxObjectPtr,
                    void *box,
                    long message,
                    long arg,
                    char *dstString)
{
    typedef enum _InletAssistantType {
        INLET = 1,
        OUTLET = 2,
    } InletAssistantType;
    
    switch ((InletAssistantType)message)
    {
        case INLET: // inletMessage
            switch (arg)
            {
                case 0:
                    sprintf(dstString, "list:list of bytes");
                    break;
                case 1:
                    sprintf(dstString, "int: 1 or 0 toggles endianness of byte output");
                default:
                    sprintf(dstString, "some other inlet");
            }
            break;
        case OUTLET:  // outletMessage
            switch (arg)
            {
                case 0:
                    sprintf(dstString, "list:output list elements matching fmt arguments");
                    break;
                default:
                    sprintf(dstString, "some other outlet");
            }
            break;
    }
}

//------------------------------------------------------------------------------

/// This gets called when we receive a bang
/// @param maxObjectPtr object pointer
void onBang(MaxExternalObject* maxObjectPtr)
{
    
}

//------------------------------------------------------------------------------

/// This gets called when a list is sent to the object
/// @param maxObjectPtr object pointer
/// @param s message selector contains the text of a message and a pointer to the message object
/// @param argc number of atoms in the argv array
/// @param argv array of atoms holding the arguments.
void onList(MaxExternalObject* maxObjectPtr,
            t_symbol *s,
            long argc,
            t_atom *argv)
{
    if (!maxObjectPtr->outputList)
        return;
    
    int numAtoms = 0;
    size_t byteOffset = 0;
    
    for (int formatIndex = 0; formatIndex < maxObjectPtr->outputListSize; formatIndex++)
    {
        FormatDescriptor* format = maxObjectPtr->outputListElementFormats + formatIndex;
        
        size_t dataSize = 0;
        
        switch (format->type)
        {
            case BYTE_OUT:
            case CHAR_OUT:
                dataSize = 1;
                break;
            case INT16_OUT:
            case UINT16_OUT:
                dataSize = 2;
                break;
            case INT32_OUT:
            case UINT32_OUT:
            case FLOAT_OUT:
                dataSize = 4;
                break;
            case INT64_OUT:
            case UINT64_OUT:
            case DOUBLE_OUT:
                dataSize = 8;
                break;
            case STRING_OUT:
                dataSize = (format->stringLength == -1) ? argc-byteOffset : format->stringLength;
                break;
            case INVALID_OUT:
            case UNKNOWN_OUT:
            default:
                break;
        }
        
        if(byteOffset > argc 
           || dataSize > (size_t)argc - byteOffset
           || numAtoms >= maxObjectPtr->outputListSize)
           break;
                
        switch (format->type)
        {
            case BYTE_OUT:
                atom_setlong(maxObjectPtr->outputList + formatIndex,
                             atom_getlong(argv+byteOffset));
                break;
            case INT16_OUT:
            case INT32_OUT:
            case INT64_OUT:
                atom_setlong(maxObjectPtr->outputList + formatIndex,
                             bytesToInt(dataSize, argv + byteOffset, format->littleEndian));
                break;
            case UINT16_OUT:
            case UINT32_OUT:
            case UINT64_OUT:
                atom_setlong(maxObjectPtr->outputList + formatIndex,
                             bytesToUInt(dataSize, argv + byteOffset, format->littleEndian));
                break;
            case FLOAT_OUT:
                atom_setfloat(maxObjectPtr->outputList + formatIndex,
                             bytesToFloat(dataSize, argv + byteOffset, format->littleEndian));
                break;
            case DOUBLE_OUT:
                atom_setfloat(maxObjectPtr->outputList + formatIndex,
                             bytesToDouble(dataSize, argv + byteOffset, format->littleEndian));
                break;
            case CHAR_OUT:
            case STRING_OUT:
                atom_setsym(maxObjectPtr->outputList + formatIndex,
                            bytesToSymbol(dataSize, argv + byteOffset));
                break;
            case INVALID_OUT:
            case UNKNOWN_OUT:
            default:
                numAtoms--;
                break;
        }
        byteOffset += dataSize;
        numAtoms++;
    }
        
    outlet_list(maxObjectPtr->outlet, NULL, numAtoms, maxObjectPtr->outputList);

    if(byteOffset < argc)
        onList(maxObjectPtr, s, argc-byteOffset, argv + byteOffset);
}
//------------------------------------------------------------------------------
void onInt (MaxExternalObject* maxObjectPtr, t_atom_long intIn)
{
    t_atom byteAtoms[8];
    intToByteAtoms(intIn, &byteAtoms, maxObjectPtr->byteOutputLittleEndian);
    outlet_list(maxObjectPtr->outlet, NULL, 8, byteAtoms);
}
//------------------------------------------------------------------------------
/// This gets called when we receive a float
/// @param maxObjectPtr object pointer
/// @param floatIn
void onFloat(MaxExternalObject* maxObjectPtr, double floatIn)
{
    t_atom byteAtoms[8];
    floatToByteAtoms(floatIn, &byteAtoms, maxObjectPtr->byteOutputLittleEndian);
    outlet_list(maxObjectPtr->outlet, NULL, 8, byteAtoms);
}

//------------------------------------------------------------------------------

/// If any message is recieved an we have not already dealt with it
/// @param maxObjectPtr object pointer
/// @param s message selector contains the text of a message and a pointer to the message object
/// @param argc number of atoms in the argv array
/// @param argv array of atoms holding the arguments.
void onAnyMessage(MaxExternalObject* maxObjectPtr, t_symbol *s, long argc, t_atom *argv)
{
    object_post( (t_object*)maxObjectPtr,
                "This method was invoked by sending the ’%s’ message to this object.",
                s->s_name);
}

void toggleEndianness(MaxExternalObject *maxObjectPtr, long n)
{
    maxObjectPtr->byteOutputLittleEndian = (n==0);
}

//------------------------------------------------------------------------------
/// Bundle all class_addmethod calls into one function.
/// @param c max external class pointer
void coupleMethodsToExternal( t_class* c)
{
    class_addmethod(c, (method)onBang, "bang", 0);
    class_addmethod(c, (method)onList, "list", A_GIMME, 0);
    class_addmethod(c, (method)onFloat, "float", A_FLOAT, 0);
    class_addmethod(c, (method)onInt, "int", A_LONG, 0);
    class_addmethod(c, (method)inletAssistant,"assist", A_CANT,0);
    class_addmethod(c, (method)onAnyMessage, "anything", A_GIMME, 0);
    class_addmethod(c, (method)toggleEndianness, "in1", A_LONG, 0);
}
//------------------------------------------------------------------------------
int C74_EXPORT main(void)
{
    t_class* c = class_new("byte-cast",
                           (method)myExternalConstructor,
                           (method)myExternDestructor,
                           (short)sizeof(MaxExternalObject),
                           0L,
                           A_GIMME,
                           0);
    
    coupleMethodsToExternal(c);
    
    class_register(CLASS_BOX, c);
    
    myExternClass = c;
    
    return 0;
}
//------------------------------------------------------------------------------
bool parseFormat(FormatDescriptor* x, const char* format)
{
    bool valid = false;
    
    x->type = INVALID_OUT;
    x->stringLength = 0;
    x->littleEndian = false;
    
    if (!format || !format[0])
        return valid;
    
    
    valid = true;
    switch (format[0])
    {
        case 'b':
            x->type = BYTE_OUT;
            for(int i = 1; i < strlen(format); i++)
                switch (format[i])
                {
                    case '<':
                        x->littleEndian = true;
                        break;
                    case '>':
                        x->littleEndian = false;
                        break;
                    default:
                        x->type = INVALID_OUT;
                        break;
                }
            break;
        case 'h':
            x->type = INT16_OUT;
            for(int i = 1; i < strlen(format); i++)
            {
                switch (format[i])
                {
                    case 'u':
                        x->type = UINT16_OUT;
                        break;
                    case '<':
                        x->littleEndian = true;
                        break;
                    case '>':
                        x->littleEndian = false;
                        break;
                    default:
                        x->type = INVALID_OUT;
                        break;
                }
            }
            break;
        case 'i':
        case 'd':
            x->type = INT32_OUT;
            for(int i = 1; i < strlen(format); i++)
            {
                switch (format[i])
                {
                    case 'u':
                        x->type = UINT32_OUT;
                        break;
                    case '<':
                        x->littleEndian = true;
                        break;
                    case '>':
                        x->littleEndian = false;
                        break;
                    default:
                        x->type = INVALID_OUT;
                        break;
                }
            }
            break;
        case 'u':
            x->type = UINT32_OUT;
            for(int i = 1; i < strlen(format); i++)
            {
                switch (format[i])
                {
                    case '<':
                        x->littleEndian = true;
                        break;
                    case '>':
                        x->littleEndian = false;
                        break;
                    default:
                        x->type = INVALID_OUT;
                        break;
                }
            }
            break;
        case 'l':
            x->type = INT64_OUT;
            for(int i = 1; i < strlen(format); i++)
            {
                switch (format[i])
                {
                    case 'f':
                        x->type = DOUBLE_OUT;
                        break;
                    case 'u':
                        x->type = UINT64_OUT;
                        break;
                    case '<':
                        x->littleEndian = true;
                        break;
                    case '>':
                        x->littleEndian = false;
                        break;
                    default:
                        x->type = INVALID_OUT;
                        break;
                }
            }
            break;
        case 'f':
            x->type = FLOAT_OUT;
            for(int i = 1; i < strlen(format); i++)
            {
                switch (format[i])
                {
                    case '<':
                        x->littleEndian = true;
                        break;
                    case '>':
                        x->littleEndian = false;
                        break;
                    default:
                        x->type = INVALID_OUT;
                        break;
                }
            }
            break;
        case 'c':
            x->type = CHAR_OUT;
            for(int i = 1; i < strlen(format); i++)
                x->type = INVALID_OUT;
            break;
        case 's':
            x->type = STRING_OUT;
            
            if (format[1] != '\0')
            {
                char* end;
                long length = strtol(format + 1, &end, 10);
                
                if (*end != '\0' || length <= 0)
                {
                    x->type = INVALID_OUT;
                    break;
                }
                
                x->stringLength = length;
            }
            else
            {
                x->stringLength = -1;
            }
            break;
            
        default:
            x->type = INVALID_OUT;
            valid = false;
            break;
    }
    
    switch (x->type) {
        case INVALID_OUT:
        case UNKNOWN_OUT:
            valid = false;
            break;
    }
    
    return valid;
}

bool validateFormats(FormatDescriptor* listAtomFormats, long argc, t_atom *argv)
{
    if (!argc)
        return false;
    
    for (long i = 0; i < argc; i++)
    {
        if (atom_gettype(argv + i) != A_SYM)
            return false;
        
        t_symbol* format = atom_getsym(argv + i);
        
        if (!parseFormat(listAtomFormats + i, format->s_name))
            return false;
        
    }
    
    return true;
}
