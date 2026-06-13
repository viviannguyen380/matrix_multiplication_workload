# matrix_multiplication_workload
This is documentation of the custom workload we used to analyze cache coherence protocols to read in a .mtx file and repeatedly perform matrix multiplication for gem5.
In gem5, to obtain the results highlighted, we ran commands using the format in gem5:
1. Build the binary associated with the cache coherence protocol you want to examine.
2. Run the command (replace all <> with the specified value)
export OMP_NUM_THREADS=1
   ./<your_binary_path> \
  --outdir=<your_output_directory> \
    configs/deprecated/example/se.py \
  --ruby \
  --num-cpus=4 \
  --cpu-type=X86MinorCPU \
  --cacheline_size=128 \
  --l1i_size=32kB --l1d_size=32kB \
  --l1i_assoc=1 --l1d_assoc=1 \
  --l2cache --l2_size=512kB --l2_assoc=1 \
  --cmd="<path to TEST_DIR>/matrix_tes>" \ 
  --options="$PWD/my_tests/hb685.mtx <iterations> <num_cpus>"

   

