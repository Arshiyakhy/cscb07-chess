#ifndef NEURALEVALUATOR_H
#define NEURALEVALUATOR_H

#include "evaluator.h"
class NeuralEvaluator : public Evaluator
{
public:
    int evaluate(const Board &b) const override;
};
#endif