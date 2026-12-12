#ifndef CONVERT_H_
#define CONVERT_H_

#include <stdbool.h>
#include "iec60870_common.h"

/* returns 0 if str is not a supported type */
IEC60870_5_TypeID getTypeIdFromString(const char * str);
QualityDescriptor getQualityDescriptorFromString(const char * str);
/* true if str is the "command" type used for server commands (e.g. shutdown) */
bool isCommandString(const char * str);


#endif // CONVERT_H_
