#include <iostream>
#include <sstream>

#include "twoNibbles.hpp"

enum class ACTION_TYPE : uint8_t
{
    Snapshot = 0,
    Trade = 1,
    Quote = 2,
    Refresh = 4,
    OpenInterest = 5
};

struct ActionTypeAndQuoteMask : public TwoNibbles
{
    template <ACTION_TYPE actionType>
    void setActionType()
    {
        setLHS<static_cast<uint8_t>(actionType)>();
    }

    void setQuoteMask(const bool hasBidPrice, const bool hasBidSize, const bool hasAskPrice, const bool hasAskSize)
    {
        const uint8_t quoteMask = ((static_cast<uint8_t>(hasBidPrice) << 0) |
                                   (static_cast<uint8_t>(hasBidSize) << 1) |
                                   (static_cast<uint8_t>(hasAskPrice) << 2) |
                                   (static_cast<uint8_t>(hasAskSize) << 3));

        setRHS(quoteMask);
    }

    bool hasBidPrice() const
    {
        return rhsHas0001();
    }

    bool hasBidSize() const
    {
        return rhsHas0010();
    }

    bool hasAskPrice() const
    {
        return rhsHas0100();
    }

    bool hasAskSize() const
    {
        return rhsHas1000();
    }

    std::string toString() const
    {
        std::ostringstream oss;
        oss << "ActionType: " << static_cast<int>(getLHS())
            << ", QuoteMask: " << static_cast<int>(getRHS());
        return oss.str();
    }
};

struct QuoteCond3Cond4 : public TwoNibbles
{
    QuoteCond3Cond4(const uint8_t quoteCond3 = NIBBLE_1111, const uint8_t quoteCond4 = NIBBLE_1111)
        : TwoNibbles(quoteCond3, quoteCond4) {}

    uint8_t getQuoteCond3() const
    {
        return getLHS();
    }

    uint8_t getQuoteCond4() const
    {
        return getRHS();
    }

    void setQuoteCond3(const uint8_t quoteCond3)
    {
        setLHS(quoteCond3);
    }

    void setQuoteCond4(const uint8_t quoteCond4)
    {
        setRHS(quoteCond4);
    }

    std::string toString() const
    {
        std::ostringstream oss;
        oss << "QuoteCond3: " << static_cast<int>(getQuoteCond3())
            << ", QuoteCond4: " << static_cast<int>(getQuoteCond4());
        return oss.str();
    }
};

int main()
{
    ActionTypeAndQuoteMask actionTypeAndQuoteMask;
    actionTypeAndQuoteMask.setActionType<ACTION_TYPE::Refresh>();
    std::cout << actionTypeAndQuoteMask.toString() << std::endl;
}