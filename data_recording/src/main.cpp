#include <boost/property_tree/json_parser.hpp>
#include <boost/property_tree/ptree.hpp>

#include "globalLoggerQuill.hpp"

#include "contractSink.hpp"
#include "rawDataSink.hpp"
#include "subscriptionHandler.hpp"
#include "contractHandler.hpp"
#include "liveSources.hpp"
#include "fileParserSource.hpp"
#include "settings.hpp"

namespace pt = boost::property_tree;

int main(int argc, char *argv[])
{
    if (argc != 4)
    {
        std::cerr << "Usage: ./main ../config.json log.txt 2" << std::endl;
        return 1;
    }

    initialize_global_logger(argv[2], std::stoi(argv[3]));

    pt::ptree jsonObj;
    pt::read_json(argv[1], jsonObj);

    {
#ifdef CONTRACT
        ContractSink processor(jsonObj);
        ContractHandler<ContractSink> handler(jsonObj, &processor);
        ContractLoader<ContractHandler<ContractSink>, ContractDumpSettings> dataLoader(jsonObj, &handler);
#endif

#ifdef RECORD
        RawDataSink processor(jsonObj);
        SubscriptionHandler<RawDataSink> handler(jsonObj, &processor);
        RawDataLoader<SubscriptionHandler<RawDataSink>, DataRecorderSettings> dataLoader(jsonObj, &handler);
#endif

#ifdef FILE_PARSER
        ContractSink processor(jsonObj);
        ContractHandler<ContractSink> handler(jsonObj, &processor);
        FileParserSource<ContractHandler<ContractSink>> dataLoader(jsonObj, &handler);
#endif

        dataLoader.run();
    }

    shutdown_logger();
}