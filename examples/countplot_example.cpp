#include "CountPlot.hpp"
#include "Renderer.hpp"
#include "ImageExporter.hpp"
#include "DataLoader.hpp"
#include "DataProcessor.hpp"
#include <iostream>
#include <exception>
int main(){
 try {
  auto rows=DataProcessor::cleanRows(DataLoader::loadCSV("data/input/student_marks.csv"));
  auto categories=DataProcessor::getColumn(rows,1);
  auto counts=CountPlot::calculate(categories);
  auto svg=Renderer::renderCountPlot(counts,800,500,"Student categories");
  ImageExporter::saveSVG(svg,"countplot_example.svg");
  std::cout<<"Count plot created\n";
  return 0;
 } catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
