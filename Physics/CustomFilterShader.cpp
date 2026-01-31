#include "CustomFilterShader.h"
#include "PhysicsLayers.h"

PxFilterFlags CustomFilterShader(
    PxFilterObjectAttributes attributes0, PxFilterData filterData0,
    PxFilterObjectAttributes attributes1, PxFilterData filterData1,
    PxPairFlags& pairFlags,
    const void*, PxU32)
{
    if ((filterData0.word0 & CG_BALL) && (filterData1.word0 & CG_BALL))
        return PxFilterFlag::eSUPPRESS;

    if ((filterData0.word0 & filterData1.word1) == 0 ||
        (filterData1.word0 & filterData0.word1) == 0)
        return PxFilterFlag::eSUPPRESS;

    pairFlags =
        PxPairFlag::eCONTACT_DEFAULT |
        PxPairFlag::eNOTIFY_TOUCH_FOUND;

    return PxFilterFlag::eDEFAULT;
}
