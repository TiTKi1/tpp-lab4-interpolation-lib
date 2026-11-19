#include "InterpolationExceptions.h"
#include "InterpolationTask.h"

#include <gtest/gtest.h>

#include <limits>
#include <stdexcept>

// --- Коректна поведінка основних операцій ------------------------------

TEST(InterpolationTask, ConstructsWithValidNodes)
{
    InterpolationTask task({0.0, 1.0, 2.0}, {0.0, 1.0, 4.0});
    EXPECT_EQ(task.nodeCount(), 3u);
}

TEST(InterpolationTask, LinearInterpolationAtMidpoint)
{
    InterpolationTask task({0.0, 2.0}, {0.0, 4.0});
    EXPECT_NEAR(task.interpolateLinear(1.0), 2.0, 1e-9);
}

TEST(InterpolationTask, LagrangeReproducesQuadraticExactly)
{
    // y = x^2 за трьома вузлами відтворюється поліномом Лагранжа точно.
    InterpolationTask task({0.0, 1.0, 2.0}, {0.0, 1.0, 4.0});
    EXPECT_NEAR(task.interpolateLagrange(1.5), 2.25, 1e-9);
    EXPECT_NEAR(task.interpolateLagrange(0.5), 0.25, 1e-9);
}

TEST(InterpolationTask, ConstructorSortsUnorderedNodes)
{
    InterpolationTask task({2.0, 0.0, 1.0}, {4.0, 0.0, 1.0});
    EXPECT_NEAR(task.nodeX(0), 0.0, 1e-9);
    EXPECT_NEAR(task.nodeX(1), 1.0, 1e-9);
    EXPECT_NEAR(task.nodeX(2), 2.0, 1e-9);
}

// --- Граничні значення --------------------------------------------------

TEST(InterpolationTask, BoundaryPointsAreAllowedWithoutExtrapolation)
{
    InterpolationTask task({0.0, 1.0, 2.0}, {0.0, 1.0, 4.0});
    EXPECT_NEAR(task.interpolateLinear(0.0), 0.0, 1e-9);
    EXPECT_NEAR(task.interpolateLinear(2.0), 4.0, 1e-9);
}

TEST(InterpolationTask, ExtrapolationAllowedWhenRequested)
{
    InterpolationTask task({0.0, 1.0}, {0.0, 1.0});
    EXPECT_NEAR(task.interpolateLinear(5.0, /*allowExtrapolation=*/true), 5.0, 1e-9);
}

// --- Сценарії помилок (варіант 3: Інтерполяція) --------------------------

TEST(InterpolationTaskErrors, EmptyNodeSetThrows)
{
    EXPECT_THROW({ InterpolationTask task({}, {}); }, EmptyNodeSetError);
}

TEST(InterpolationTaskErrors, InvalidNodeCountThrowsOnMismatchedSizes)
{
    EXPECT_THROW({ InterpolationTask task({1.0, 2.0}, {1.0}); }, InvalidNodeCountError);
}

TEST(InterpolationTaskErrors, InvalidNodeCountThrowsOnSingleNode)
{
    EXPECT_THROW({ InterpolationTask task({1.0}, {1.0}); }, InvalidNodeCountError);
}

TEST(InterpolationTaskErrors, DuplicateAbscissaThrows)
{
    EXPECT_THROW(
        { InterpolationTask task({1.0, 2.0, 2.0}, {1.0, 2.0, 3.0}); },
        DuplicateAbscissaError);
}

TEST(InterpolationTaskErrors, NonFiniteValueThrowsOnNaN)
{
    const double nan = std::numeric_limits<double>::quiet_NaN();
    EXPECT_THROW(
        { InterpolationTask task({1.0, 2.0}, {1.0, nan}); },
        NonFiniteValueError);
}

TEST(InterpolationTaskErrors, NonFiniteValueThrowsOnInf)
{
    const double inf = std::numeric_limits<double>::infinity();
    EXPECT_THROW(
        { InterpolationTask task({1.0, inf}, {1.0, 2.0}); },
        NonFiniteValueError);
}

TEST(InterpolationTaskErrors, ExtrapolationNotSupportedThrowsOutsideRange)
{
    InterpolationTask task({0.0, 1.0}, {0.0, 1.0});
    EXPECT_THROW(task.interpolateLinear(5.0), ExtrapolationNotSupportedError);
}

TEST(InterpolationTaskErrors, NodeAccessOutOfRangeThrowsStdOutOfRange)
{
    InterpolationTask task({0.0, 1.0}, {0.0, 1.0});
    EXPECT_THROW(task.nodeX(10), std::out_of_range);
    EXPECT_THROW(task.nodeY(10), std::out_of_range);
}

// --- Інваріанти -----------------------------------------------------------

TEST(InterpolationTaskInvariants, NodeCountMatchesXsAndYsSize)
{
    InterpolationTask task({0.0, 1.0, 2.0}, {0.0, 1.0, 2.0});
    EXPECT_EQ(task.nodeCount(), task.xs().size());
    EXPECT_EQ(task.nodeCount(), task.ys().size());
}

TEST(InterpolationTaskInvariants, AbscissasRemainSortedAfterConstruction)
{
    InterpolationTask task({3.0, 1.0, 2.0}, {9.0, 1.0, 4.0});
    const auto& xs = task.xs();
    for (std::size_t i = 1; i < xs.size(); ++i)
    {
        EXPECT_LT(xs[i - 1], xs[i]);
    }
}

// --- Strong-гарантія безпеки щодо винятків --------------------------------

TEST(InterpolationTaskStrongGuarantee, FailedReplaceNodesLeavesObjectUnchanged)
{
    InterpolationTask task({0.0, 1.0, 2.0}, {0.0, 2.0, 4.0});
    const std::vector<double> xsBefore = task.xs();
    const std::vector<double> ysBefore = task.ys();

    EXPECT_THROW(
        task.replaceNodes({5.0, 5.0, 6.0}, {1.0, 2.0, 3.0}),
        DuplicateAbscissaError);

    EXPECT_EQ(task.xs(), xsBefore);
    EXPECT_EQ(task.ys(), ysBefore);
}

TEST(InterpolationTaskStrongGuarantee, SuccessfulReplaceNodesUpdatesState)
{
    InterpolationTask task({0.0, 1.0}, {0.0, 1.0});
    task.replaceNodes({10.0, 20.0, 30.0}, {100.0, 200.0, 300.0});

    EXPECT_EQ(task.nodeCount(), 3u);
    EXPECT_NEAR(task.nodeX(0), 10.0, 1e-9);
}

// --- noexcept-гарантії (перевіряються статично, під час компіляції) ------

static_assert(noexcept(std::declval<InterpolationTask&>().nodeCount()),
              "nodeCount() має бути noexcept");
static_assert(noexcept(std::declval<InterpolationTask&>().swap(std::declval<InterpolationTask&>())),
              "swap() має бути noexcept");
