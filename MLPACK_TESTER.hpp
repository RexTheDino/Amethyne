//
//  MLPACK_TESTER.hpp
//  Amethyne
//
//  Created by RexTheDino on 12/24/26.
//

#pragma once
#include <iostream>
#include <mlpack.hpp>
#include "Metadata.h"
#include <cmath>

namespace neuralNetworkDetail{
    arma::mat returnRequestedMatrices(uint rows, uint columns);//1 row == 1 variable! columns == numPts
}

class neuralNetworkTester{
private:
    arma::mat matrixVec;
    
    mlpack::FFN<mlpack::MeanSquaredError, mlpack::RandomInitialization> returnInitializedModel(const std::vector<std::vector<double>>& inputDataVectors, const std::vector<double> feedbackVec);
    arma::mat returnPredictedDat(mlpack::FFN<mlpack::MeanSquaredError, mlpack::RandomInitialization>& predictor);
    
public:
    std::vector<double> returnModelPredictions(const std::vector<std::vector<double>>& inputVectors, const std::vector<double>& feedbackVec, const std::vector<std::vector<double>>& actionsToTestWith, const std::vector<double>& observedResultsToTestWith);
};
