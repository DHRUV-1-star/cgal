#include <CGAL/Exact_predicates_exact_constructions_kernel.h>
#include <CGAL/Exact_rational.h>
#include <CGAL/Simple_cartesian.h>
#include <CGAL/Polygon_set_2.h>
#include <CGAL/Boolean_set_operations_2.h>

#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#define CHECK(cond)                                                            \
  do {                                                                         \
    if (!(cond)) {                                                             \
      throw std::runtime_error(std::string("Check failed: ") + #cond +         \
                               " at line " + std::to_string(__LINE__));        \
    }                                                                          \
  } while (false)

template <typename K>
void test_issue_9987() {
  using Point_2 = typename K::Point_2;
  using Polygon_2 = CGAL::Polygon_2<K>;
  using Polygon_with_holes_2 = CGAL::Polygon_with_holes_2<K>;
  using Polygon_set_2 = CGAL::Polygon_set_2<K>;

  Point_2 a[] = {{-10, 14}, {0, -12}, {-4, 0}, {-2, 0}, {0, 3}, {2, 0}, {4, 0}};
  Point_2 b[] = {{10, 14}, {-4, 0}, {4, 0}, {0, -12}};

  const Polygon_2 A(a, a + 7);
  const Polygon_2 B(b, b + 4);
  CHECK(A.is_simple());
  CHECK(B.is_simple());

  const Point_2 q_island(0, 1);
  const Point_2 q_hole_top(0, 3.5);
  const Point_2 q_hole_bot(0, -1);
  const Point_2 q_left(-4, 1);
  const Point_2 q_right(4, 1);

  CHECK(A.oriented_side(q_island) == CGAL::ON_NEGATIVE_SIDE);
  CHECK(B.oriented_side(q_island) == CGAL::ON_POSITIVE_SIDE);

  for (bool swap_order : {false, true}) {
    Polygon_set_2 result = swap_order ? Polygon_set_2(B) : Polygon_set_2(A);
    result.symmetric_difference(swap_order ? A : B);

    CHECK(result.is_valid());
    CHECK(result.oriented_side(q_island) == CGAL::ON_POSITIVE_SIDE);
    CHECK(result.oriented_side(q_hole_top) == CGAL::ON_NEGATIVE_SIDE);
    CHECK(result.oriented_side(q_hole_bot) == CGAL::ON_NEGATIVE_SIDE);
    CHECK(result.oriented_side(q_left) == CGAL::ON_POSITIVE_SIDE);
    CHECK(result.oriented_side(q_right) == CGAL::ON_POSITIVE_SIDE);
    CHECK(result.number_of_polygons_with_holes() == 2);

    std::vector<Polygon_with_holes_2> pwhs;
    result.polygons_with_holes(std::back_inserter(pwhs));
    CHECK(pwhs.size() == 2);
  }

  std::vector<Polygon_with_holes_2> out;
  CGAL::symmetric_difference(A, B, std::back_inserter(out));
  CHECK(out.size() == 2);
}

template <typename K>
void test_multiple_pinched_holes() {
  using Point_2 = typename K::Point_2;
  using Polygon_2 = CGAL::Polygon_2<K>;
  using Polygon_set_2 = CGAL::Polygon_set_2<K>;

  // Two notches along y = 0 pinch off two separate islands in one merge.
  Point_2 a[] = {
    {-20, 28}, {0, -12}, {-5, 0}, {-4, 0}, {-3, 1}, {-2, 0},
    {2, 0}, {3, 1}, {4, 0}, {5, 0}
  };
  Point_2 b[] = {{20, 28}, {-5, 0}, {5, 0}, {0, -12}};

  const Polygon_2 A(a, a + 10);
  const Polygon_2 B(b, b + 4);
  CHECK(A.is_simple());
  CHECK(B.is_simple());

  Polygon_set_2 result(A);
  result.symmetric_difference(B);

  CHECK(result.is_valid());
  CHECK(result.oriented_side(Point_2(-3, 0.5)) == CGAL::ON_POSITIVE_SIDE);
  CHECK(result.oriented_side(Point_2(3, 0.5)) == CGAL::ON_POSITIVE_SIDE);
  CHECK(result.oriented_side(Point_2(0, 0.5)) == CGAL::ON_NEGATIVE_SIDE);
  CHECK(result.oriented_side(Point_2(0, -1)) == CGAL::ON_NEGATIVE_SIDE);
  CHECK(result.number_of_polygons_with_holes() == 3);
}

template <typename K>
void test_nested_pinched_holes() {
  using Point_2 = typename K::Point_2;
  using Polygon_2 = CGAL::Polygon_2<K>;
  using Polygon_set_2 = CGAL::Polygon_set_2<K>;

  // Outer pair scaled by 100: central island is (-200,0)-(200,0)-(0,300).
  Point_2 a_big[] = {{-1000, 1400}, {0, -1200}, {-400, 0}, {-200, 0}, {0, 300}, {200, 0}, {400, 0}};
  Point_2 b_big[] = {{1000, 1400}, {-400, 0}, {400, 0}, {0, -1200}};

  // Inner pair shifted to (0, 100), strictly inside (-200,0)-(200,0)-(0,300).
  Point_2 a_small[] = {{-10, 114}, {0, 88}, {-4, 100}, {-2, 100}, {0, 103}, {2, 100}, {4, 100}};
  Point_2 b_small[] = {{10, 114}, {-4, 100}, {4, 100}, {0, 88}};

  std::vector<Polygon_2> pgns = {
    Polygon_2(a_big, a_big + 7),
    Polygon_2(b_big, b_big + 4),
    Polygon_2(a_small, a_small + 7),
    Polygon_2(b_small, b_small + 4)
  };
  for (const auto& p : pgns)
    CHECK(p.is_simple());

  // Aggregated symmetric difference triggers nested pinched holes in one pass.
  Polygon_set_2 result;
  result.symmetric_difference(pgns.begin(), pgns.end());

  CHECK(result.is_valid());
  CHECK(result.oriented_side(Point_2(0, 101)) == CGAL::ON_NEGATIVE_SIDE);
  CHECK(result.oriented_side(Point_2(0, 103.5)) == CGAL::ON_POSITIVE_SIDE);
  CHECK(result.oriented_side(Point_2(-4, 101)) == CGAL::ON_NEGATIVE_SIDE);
  CHECK(result.oriented_side(Point_2(0, 50)) == CGAL::ON_POSITIVE_SIDE);
  CHECK(result.oriented_side(Point_2(0, 350)) == CGAL::ON_NEGATIVE_SIDE);
}

int main() {
  using Epeck = CGAL::Exact_predicates_exact_constructions_kernel;
  using Rational_kernel = CGAL::Simple_cartesian<CGAL::Exact_rational>;

  test_issue_9987<Epeck>();
  test_issue_9987<Rational_kernel>();
  test_multiple_pinched_holes<Epeck>();
  test_multiple_pinched_holes<Rational_kernel>();
  test_nested_pinched_holes<Epeck>();
  test_nested_pinched_holes<Rational_kernel>();

  std::cout << "All tests passed." << std::endl;
  return EXIT_SUCCESS;
}
