#ifndef BORKA_ANIMATION_H
#define BORKA_ANIMATION_H

#include "borka_component.h"

/**
 * @brief Plays an animation from its first frame.
 *
 * Also starts over if the animation is already playing. To only switch when it
 * is another one, compare them first:
 *
 * @code
 * if (animator->animation != &animations->run)
 *   br_animator_play(animator, &animations->run);
 * @endcode
 *
 * @param animator Animator to play it. Must not be NULL.
 * @param animation Animation to play. Must not be NULL, and has to outlive the
 * animator.
 */
void br_animator_play(BrAnimator *animator, const BrAnimation *animation);

#endif // BORKA_ANIMATION_H
