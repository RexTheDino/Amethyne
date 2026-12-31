//
//  MLPACK_TESTER.cpp
//  Amethyne
//
//  Created by RexTheDino on 12/24/26.
//

#include "MLPACK_TESTER.hpp"
#include "Initialization_Data_header.hpp"

//POV you know to make a symbolic regression engine that can generate taylor approximations of nested trigonometric functions without ever being gven any kind of equation structure or dimensional analysis units
//but have to look up how to program a simple neural network...

using namespace mlpack;

arma::mat neuralNetworkDetail::returnRequestedMatrices(uint rows, uint columns){
    arma::mat returnMatrix(rows, columns);
    return returnMatrix;
}

mlpack::FFN<mlpack::MeanSquaredError, mlpack::RandomInitialization> neuralNetworkTester::returnInitializedModel(const std::vector<std::vector<double>>& inputDataVectors, const std::vector<double> feedbackVec){
    
    assert(inputDataVectors.size() > 0 && !feedbackVec.empty() && feedbackVec.size() == inputDataVectors[0].size());
    arma::mat inputMatrix = neuralNetworkDetail::returnRequestedMatrices(inputDataVectors.size(), inputDataVectors[0].size());
    arma::mat feedbackMatrix = neuralNetworkDetail::returnRequestedMatrices(1, feedbackVec.size());
    
    uint numPts = feedbackVec.size();
    
    for(int i = 0; i < numPts; i++){
        for(int q = 0; q < inputDataVectors.size(); q++){
            inputMatrix(q, i) = inputDataVectors[q][i];
        }
        feedbackMatrix(0, i) = feedbackVec[i];
    }
    
    FFN<MeanSquaredError, RandomInitialization> neuralNetwork;
    neuralNetwork.Add<Linear>(16);
    neuralNetwork.Add<ReLU>();
    neuralNetwork.Add<Linear>(1);
    
    ens::Adam optimizer(0.001, 16, 0.9, 0.999, 1e-8, 128 * 200, 1e-6);
    neuralNetwork.Train(inputMatrix, feedbackMatrix, optimizer);
    
    return neuralNetwork;
}

std::vector<double> neuralNetworkTester::returnModelPredictions(const std::vector<std::vector<double>>& inputVectors, const std::vector<double>& feedbackVec, const std::vector<std::vector<double>>& actionsToTestWith, const std::vector<double>& observedResultsToTestWith){
    
    auto neuralNetwork = returnInitializedModel(inputVectors, feedbackVec);
    
    std::vector<double> actionsFlattenedVec;
    for(const auto& actionVec : actionsToTestWith){
        actionsFlattenedVec.insert(actionsFlattenedVec.end(), actionVec.begin(), actionVec.end());
    }
    
    arma::mat actionsMatrix = arma::mat(actionsFlattenedVec.data(), observedResultsToTestWith.size(), actionsToTestWith.size()).t();
    arma::mat predictionsMatrix;
    
    neuralNetwork.Predict(actionsMatrix, predictionsMatrix);
    
    std::vector<double> predictionsVec;
    predictionsVec.insert(predictionsVec.begin(), predictionsMatrix.begin(), predictionsMatrix.end());
    
    return predictionsVec;
}
