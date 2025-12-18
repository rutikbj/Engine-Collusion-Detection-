#include <vector>
#include "CsvProcessor.h"
#include <iostream>
#include "CsvProcessing.h"
#include "Logging.h"
#include "json.hpp"

int main()
{	

	CsvProcessor csvProcessor;  
	CsvProcessing csvProcessing;
	Logging logging;

	//loading csv  
	std::vector<Asset> old_data = csvProcessor.load_csv("old.csv",logging);
	std::vector<Asset> new_data = csvProcessor.load_csv("new.csv",logging);

	// compare all the assets 
	csvProcessing.compare_assets(old_data, new_data,logging);

}

