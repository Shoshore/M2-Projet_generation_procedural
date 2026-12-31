#ifndef LAND_PIPELINE_H
#define LAND_PIPELINE_H

#include "OMP.h"
#include "Utils.h"

class LandPipeline {
  public:
    LandPipeline();

    void learning_dic(int R, const HeightMap &map);

    std::vector<Patch> extract_patches(const HeightMap &map, int R, int step);

    std::vector<SparsePrimitive> decompose(const std::vector<Patch> &patches,
                                           const Eigen::MatrixXd &D, int s);

    HeightMap reconstruct(const std::vector<SparsePrimitive> &prims,
                          const Eigen::MatrixXd &D, int R, int scale, int width,
                          int height) const;

    static void patches_to_matrices(const std::vector<Patch> &patches,
                                    Eigen::MatrixXd &F,
                                    Eigen::MatrixXd &candidates,
                                    std::vector<int> &kept);

    std::vector<int> learn_dictionary(const Eigen::MatrixXd &F,
                                      const Eigen::MatrixXd &candidates, int N,
                                      int s, int max_iter, unsigned seed);

    HeightMap amplification(const HeightMap &map, const HeightMap &high_res_map,
                            int R, int nb_atom, int step, int s, int max_iter,
                            unsigned seed, int f);

    // M atomes analytiques tirés au hasard (Le dic D~ là >:c)
    std::vector<NoiseAtom> make_noise_atoms(NoiseType type, int M, int R,
                                            unsigned seed) const;

  private:
    double upsample(const HeightMap &m, int x, int y, int f);
    HeightMap
    amplification_reconstruction(const HeightMap &low_res_map,
                                 const std::vector<SparsePrimitive> &sparses,
                                 const Eigen::MatrixXd &D_high, int R, int f,
                                 const std::string &path);
    Patch extract(const HeightMap &map, int cx, int cy,
                  const Order &orders) const;

    OMP omp;
    std::vector<Patch> low_res_patches;
    std::vector<Patch> high_res_patches;
    const HeightMap *high_res_map = nullptr;
    int radius;
    int step;
    int s;
};

#endif
