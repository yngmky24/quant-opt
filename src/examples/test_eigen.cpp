#include <iostream>
#include <Eigen/Dense>

int main() {
  Eigen::Vector3d v(1.0,2.0,3.0);

  Eigen::Matrix3d m = Eigen::Matrix3d::Identity();

  Eigen::Vector3d result = m * v;

  std::cout << "Result vector: [" << result.transpose() << "]\n";
  std::cout << "Vector norm: " << result.norm() << "\n";

  return 0;
}
