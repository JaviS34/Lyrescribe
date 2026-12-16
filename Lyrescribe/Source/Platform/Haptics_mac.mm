#import <AppKit/AppKit.h>
#include "Platform/Haptics.h"

namespace Haptics
{

    void tick()
    {
        [[NSHapticFeedbackManager defaultPerformer]
                performFeedbackPattern:NSHapticFeedbackPatternAlignment
                       performanceTime:NSHapticFeedbackPerformanceTimeNow];
    }
}
