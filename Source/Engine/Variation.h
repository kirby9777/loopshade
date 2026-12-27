#pragma once

#include "Engine/Types.h"

#include <vector>

namespace looplab
{

Variation generateVariation(const Variation& source,
                            const VariationParams& params,
                            int numSlices);

void applySliceLocks(Variation& variation, const std::vector<Slice>& slices);
void resizePattern(Variation& variation, int bars, int numSlices);

} // namespace looplab
