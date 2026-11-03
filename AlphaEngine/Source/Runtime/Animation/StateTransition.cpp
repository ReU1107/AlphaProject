#include "StateTransition.h"

namespace Alpha::Animation
{
    void StateTransition::AddCondition(const Condition& condition)
    {
        m_conditions.push_back(condition);
    }

    bool StateTransition::CanTransition(const ParameterContext& ctx) const
	{
		if (m_conditions.empty())
			return true;

        switch (m_condition_type)
        {
        case EConditionType::All:
            for (const auto& condition : m_conditions)
            {
                // 1つでもダメなら偽
                if (!condition.Evaluate(ctx)) 
                    return false;
            }
        return true;
        case EConditionType::Any:
            for (const auto& condition : m_conditions)
            { 
                // 1つでも良ければ真
                if (condition.Evaluate(ctx)) 
                    return true;
            }
        return false;        
        default:
            break;
        }

		return false;
	}

    void StateTransition::Accept(IVisitor* visitor)
    {

    }
}