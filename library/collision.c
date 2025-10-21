#include "collision.h"
#include "body.h"

#include <assert.h>
#include <math.h>
#include <stdlib.h>

double min_x = __DBL_MAX__;
double max_x = -__DBL_MAX__;
/**
 * Returns a list of vectors representing the edges of a shape.
 *
 * @param shape the list of vectors representing the vertices of a shape
 * @return a list of vectors representing the edges of the shape
 */
static list_t *get_edges(list_t *shape) {
  list_t *edges = list_init(list_size(shape), free);

  for (size_t i = 0; i < list_size(shape); i++) {
    vector_t *vec = malloc(sizeof(vector_t));
    assert(vec);
    *vec =
        vec_subtract(*(vector_t *)list_get(shape, i % list_size(shape)),
                     *(vector_t *)list_get(shape, (i + 1) % list_size(shape)));
    list_add(edges, vec);
  }

  return edges;
}

/**
 * Returns a vector containing the maximum and minimum length projections given
 * a unit axis and shape.
 *
 * @param shape the list of vectors representing the vertices of a shape
 * @param unit_axis the unit axis to project eeach vertex on
 * @return a vector in the form (max, min) where `max` is the maximum projection
 * length and `min` is the minimum projection length.
 */
static vector_t get_max_min_projections(list_t *shape, vector_t unit_axis) {
  double min = min_x;
  double max = max_x;

  for (size_t i = 0; i < list_size(shape); i++) {
    double dot_product = vec_dot(*(vector_t *)list_get(shape, i), unit_axis);
    if (dot_product < min) {
      min = dot_product;
    }
    if (dot_product > max) {
      max = dot_product;
    }
  }
  return (vector_t){.x = max, .y = min};
}

/**
 * Determines whether two convex polygons intersect.
 * The polygons are given as lists of vertices in counterclockwise order.
 * There is an edge between each pair of consecutive vertices,
 * and one between the first vertex and the last vertex.
 *
 * @param shape1 the first shape
 * @param shape2 the second shape
 * @return whether the shapes are colliding
 */
static collision_info_t compare_collision(list_t *shape1, list_t *shape2,
                                          double *min_overlap) {
  collision_info_t info = {.collided = true, .axis = VEC_ZERO};

  // Precompute centroids for orientation
  vector_t c1 = VEC_ZERO, c2 = VEC_ZERO;
  size_t n1 = list_size(shape1), n2 = list_size(shape2);
  for (size_t i = 0; i < n1; i++) {
    c1 = vec_add(c1, *(vector_t *)list_get(shape1, i));
  }
  for (size_t i = 0; i < n2; i++) {
    c2 = vec_add(c2, *(vector_t *)list_get(shape2, i));
  }
  c1 = vec_multiply(1.0 / n1, c1);
  c2 = vec_multiply(1.0 / n2, c2);

  // Build the edge list for shape1
  list_t *edges = get_edges(shape1);
  for (size_t i = 0; i < list_size(edges); i++) {
    // Perpendicular axis
    vector_t edge = *(vector_t *)list_get(edges, i);
    vector_t axis = vec_rotate(edge, M_PI_2);
    double len = vec_get_length(axis);
    assert(len != 0);
    vector_t unit_axis = vec_multiply(1.0 / len, axis);

    // Project both shapes
    vector_t p1 = get_max_min_projections(shape1, unit_axis);
    vector_t p2 = get_max_min_projections(shape2, unit_axis);

    // Compute overlap on this axis
    double overlap1 = p1.x - p2.y; // max1 - min2
    double overlap2 = p2.x - p1.y; // max2 - min1
    double overlap = overlap1 < overlap2 ? overlap1 : overlap2;

    // Separating axis found?
    if (overlap <= 0) {
      info.collided = false;
      list_free(edges);
      return info;
    }

    // Keep the minimum overlap (shallowest penetration)
    if (overlap < *min_overlap) {
      *min_overlap = overlap;
      vector_t dir = vec_subtract(c2, c1);
      if (vec_dot(dir, unit_axis) < 0) {
        unit_axis = vec_negate(unit_axis);
      }
      info.axis = unit_axis;
    }
  }

  list_free(edges);
  return info;
}

collision_info_t find_collision(body_t *body1, body_t *body2) {
  list_t *shape1 = body_get_shape(body1);
  list_t *shape2 = body_get_shape(body2);

  double c1_overlap = __DBL_MAX__;
  double c2_overlap = __DBL_MAX__;

  collision_info_t collision1 = compare_collision(shape1, shape2, &c1_overlap);
  collision_info_t collision2 = compare_collision(shape2, shape1, &c2_overlap);

  list_free(shape1);
  list_free(shape2);

  if (!collision1.collided) {
    return collision1;
  }

  if (!collision2.collided) {
    return collision2;
  }

  if (c1_overlap < c2_overlap) {
    return collision1;
  }
  return collision2;
}
