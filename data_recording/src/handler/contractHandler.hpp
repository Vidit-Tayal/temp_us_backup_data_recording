#pragma once

#include <boost/property_tree/json_parser.hpp>
#include <boost/property_tree/ptree.hpp>

#include "cfapi.h"
#include "handlerLive.hpp"
#include "ctfTokens.hpp"
#include "dataRecordingStructs2.hpp"
#include "globals.hpp"

namespace pt = boost::property_tree;

template <typename ProcessorT>
class ContractHandler : public HandlerLive<ProcessorT, ContractHandler<ProcessorT>>
{
private:
public:
    ContractHandler(const pt::ptree &jsonObj, ProcessorT *processorPtr) : HandlerLive<ProcessorT, ContractHandler<ProcessorT>>(jsonObj, processorPtr) {}

    void onRefreshEvent(const std::string &symbol, const cfapi::MessageEvent &event)
    {
        return;
    }

    void onUpdateEvent(const std::string &symbol, const cfapi::MessageEvent &event)
    {
        return;
    }

    void onImageEvent(const std::string &symbol, const cfapi::MessageEvent &event)
    {
        ContractStruct contract{};
        bool hasUpdate = false;

        cfapi::MessageReader &rdr = event.getReader();
        while (rdr.next() != cfapi::MessageReader::END_OF_MESSAGE)
        {
            hasUpdate = true;

            switch (rdr.getTokenNumber())
            {
            case TOKEN_ENUM_QUERY_STATUS:
                INFO("ContractHandler - Xref completion - Tag: {}, ENUM.QUERY.STATUS: {}", event.getTag(), rdr.getValueAsInteger());
                INFO("Time to Exit program now!");
                g_exitProgram.store(true, std::memory_order_release);
                return;

            case TOKEN_ENTITLEMENT_CODE:
                contract.m_entitlementCode = rdr.getValueAsInteger();
                break;
            case TOKEN_ENUM_CURRENCY:
                contract.m_enumCurrency = rdr.getValueAsInteger();
                break;
            case TOKEN_DISPLAY_PRECISION:
                contract.m_displayPrecision = rdr.getValueAsInteger();
                break;
            case TOKEN_EXPIRATION_DATE:
                contract.m_expirationDate = rdr.getValueAsInteger();
                break;
            case TOKEN_MKT_SEGMENT:
                contract.m_mktSegment = rdr.getValueAsInteger();
                break;
            case TOKEN_STRIKE_PRICE:
                contract.m_strikePrice = rdr.getValueAsDouble();
                break;
            case TOKEN_CONTRACT_SIZE:
                contract.m_contractSize = rdr.getValueAsInteger();
                break;
            case TOKEN_ENUM_CONTRACT_UNITS:
                contract.m_enumContractUnits = rdr.getValueAsInteger();
                break;
            case TOKEN_INSTR_LOCAL_TYPE:
                contract.m_instrLocalType = rdr.getValueAsString();
                break;
            case TOKEN_SYMBOL_UNDERLYING_TICKER:
                contract.m_underlyingTicker = rdr.getValueAsString();
                break;
            case TOKEN_ENUM_SRC_UNDERLYING_ID:
                contract.m_enumSrcUnderlyingId = rdr.getValueAsInteger();
                break;
            case TOKEN_ENUM_INSTR_TYPE:
                contract.m_enumInstrType = rdr.getValueAsInteger();
                break;
            case TOKEN_LOCAL_CODE:
                contract.m_localCode = rdr.getValueAsString();
                break;
            case TOKEN_SYMBOL_EXCH_TICKER:
                contract.m_symbolExchTicker = rdr.getValueAsString();
                break;
            case TOKEN_INSTR_NAME2:
                contract.m_instrName = rdr.getValueAsString();
                break;
            case TOKEN_MIC_CODE:
                contract.m_micCode = rdr.getValueAsString();
                break;
            case TOKEN_CFI_CODE:
                contract.m_cfiCode = rdr.getValueAsString();
                break;
            case TOKEN_PUT_CALL_IND:
                contract.m_putCallInd = rdr.getValueAsString();
                break;
            case TOKEN_VARIABLE_TICK_SIZE:
                contract.m_variableTickSize = rdr.getValueAsString();
                break;
            case TOKEN_OPERATING_MIC:
                contract.m_operatingMic = rdr.getValueAsString();
                break;
            case TOKEN_FIRST_TRADING_DATE:
                contract.m_firstTradingDate = rdr.getValueAsInteger();
                break;
            case TOKEN_FUND_RECORD_STATUS:
                contract.m_fundRecordStatus = rdr.getValueAsString();
                break;
            case TOKEN_BLOOMBERG_SECURITY_DESCRIPTION:
                contract.m_bloombergSecurityDescription = rdr.getValueAsString();
                break;
            case TOKEN_OPTION_EXPIRY_TYPE:
                contract.m_optionExpiryType = rdr.getValueAsString();
                break;
            case TOKEN_ENUM_BLOOMBERG_SECURITY_TYPE:
                contract.m_enumBloombergSecurityType = rdr.getValueAsInteger();
                break;
            case TOKEN_ENUM_BLOOMBERG_SECTOR_DESC:
                contract.m_enumBloombergSectorDesc = rdr.getValueAsInteger();
                break;
            case TOKEN_BLOOMBERG_EXCH_CODE:
                contract.m_bloombergExchCode = rdr.getValueAsString();
                break;
            case TOKEN_BLOOMBERG_SEC_NUM_DES:
                contract.m_bloombergSecNumDes = rdr.getValueAsString();
                break;
            case TOKEN_SYMBOL_BLOOMBERG_TICKER:
                contract.m_symbolBloombergTicker = rdr.getValueAsString();
                break;
            case TOKEN_BLOOMBERG_GLOBAL_ID:
                contract.m_bloombergGlobalId = rdr.getValueAsString();
                break;
            case TOKEN_BLOOMBERG_GLOBAL_ID_COMP:
                contract.m_bloombergGlobalIdComp = rdr.getValueAsString();
                break;
            case TOKEN_INSTR_LOCAL_TYPE2:
                contract.m_instrLocalType2 = rdr.getValueAsString();
                break;
            case TOKEN_SYMBOL_ESIGNAL_TICKER:
                contract.m_symbolEsignalTicker = rdr.getValueAsString();
                break;
            case TOKEN_ENUM_EXPIRATION_CYCLE:
                contract.m_enumExpirationCycle = rdr.getValueAsInteger();
                break;
            case TOKEN_PRODUCT_ROOT:
                contract.m_productRoot = rdr.getValueAsString();
                break;
            case TOKEN_MULTIPLIER:
                contract.m_multiplier = rdr.getValueAsInteger();
                break;
            case TOKEN_BLOOMBERG_SECURITY_NAME:
                contract.m_bloombergSecurityName = rdr.getValueAsString();
                break;
            case TOKEN_BLOOMBERG_SECURITY_TYPE2:
                contract.m_bloombergSecurityType2 = rdr.getValueAsString();
                break;
            case TOKEN_SYMBOL_BLOOMBERG_COMPOSITE_TICKER:
                contract.m_symbolBloombergCompositeTicker = rdr.getValueAsString();
                break;
            default:
                break;
            }
        }

        if (!hasUpdate || symbol.empty() || symbol[0] == '.')
        {
            return;
        }

        contract.m_symbol = symbol;
        this->m_processorPtr->onUpdate(contract);
    }
};