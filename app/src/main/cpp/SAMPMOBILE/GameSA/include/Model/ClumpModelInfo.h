//
// Created by ALYN on 17-Jan-25.
//

#ifndef SA_MP_MOBILE_CLUMPMODELINFO_H
#define SA_MP_MOBILE_CLUMPMODELINFO_H

#include "../SA.h"

namespace sa {
class CClumpModelInfo : public CBaseModelInfo {
public:
	void Init()
	{
		Memory::callFunction(*(void**) (vtable + 7 * sizeof(void*)), this);
	}
	void Shutdown()
	{
		Memory::callFunction(*(void**) (vtable + 8 * sizeof(void*)), this);
	}
	uint32_t m_animFileIndex;
};
VALIDATE_SIZE(CClumpModelInfo, (VER_x32 ? 0x3C : 0x50));
}

#endif //SA_MP_MOBILE_CLUMPMODELINFO_H
