#import <AppKit/AppKit.h>
#include "Haptics.h"

namespace Haptics
{

    void tick()
    {
        [[NSHapticFeedbackManager defaultPerformer]
                performFeedbackPattern:NSHapticFeedbackPatternAlignment
                       performanceTime:NSHapticFeedbackPerformanceTimeNow];
    }
}
