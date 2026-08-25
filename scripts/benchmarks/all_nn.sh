#!/bin/bash

set -e -x

scriptdir=$(dirname $0)

function benchmark_model() {
    local net=$1
    local outputdir=$2
    local num_runs=$3
    local num_threads=$4
    local do_cpu=$5
    local do_hero=$6

    mkdir -p $outputdir

    # Export and send model
    [[ ! -f $net.tflite ]] && python3 $scriptdir/../model_export.py $net || true
    rsync -avz --info=progress2 $net.tflite root@$XILINX_IP:/root/$net.tflite
    # Benchmark CPU
    if [ "$do_cpu" = "true" ]; then
    ssh root@$XILINX_IP "LIBHERO_LOG=0 OPENBLAS_USE_HERO=0 HERO_USE_IOMMU=1 ./benchmark_model --graph=$net.tflite --enable_op_profiling=true --num_runs=$num_runs --num_threads=$num_threads --max_secs=6000 --op_profiling_output_mode=csv --allow_dynamic_profiling_buffer_increase=true --output_filepath=$net.output_layer.bin | tee $net.log"
        scp root@$XILINX_IP:/root/$net.log $outputdir/${net}_cpu.log
        scp root@$XILINX_IP:/root/$net.output_layer.bin $outputdir/${net}_cpu.output_layer.bin
        python3 $scriptdir/../model_export.py --verify_output_file $outputdir/${net}_cpu.output_layer.bin $net
    fi
    
    # Benchmark Hero
    if [ "$do_hero" = "true" ]; then
    ssh root@$XILINX_IP "LIBHERO_LOG=0 OPENBLAS_USE_HERO=1 HERO_USE_IOMMU=1 OPENBLAS_SKIP_GEMV_T=1 ./benchmark_model --graph=$net.tflite --enable_op_profiling=true --num_runs=$num_runs --num_threads=$num_threads --max_secs=6000 --op_profiling_output_mode=csv --allow_dynamic_profiling_buffer_increase=true --output_filepath=$net.output_layer.bin | tee $net.log"
        scp root@$XILINX_IP:/root/$net.log $outputdir/${net}_hero.log
        scp root@$XILINX_IP:/root/$net.output_layer.bin $outputdir/${net}_hero.output_layer.bin
        python3 $scriptdir/../model_export.py --verify_output_file $outputdir/${net}_hero.output_layer.bin $net
    fi

    # Clean for this network
    ssh root@$XILINX_IP "rm /root/${net}*;"
}

function benchmark_all_nn() {
    local do_cpu=$1
    local do_hero=$2
    local outputdir=$scriptdir/logs/$(date +%Y%m%d_%H%M%S)
    local num_runs=5
    local num_threads=1

    for net in "squeezenet" "resnet10" "resnet18" "mobilenet_v1" "mobilenet_v2" "mobilenet_v3" "efficientnet_b0" "maxvit" "tiny_vit_5m" "tiny_vit_11m" "tinyllama_15M"; do
    #for net in "resnet18" ; do
        echo "Benchmarking model: $net"
        benchmark_model $net $outputdir $num_runs $num_threads $do_cpu $do_hero
    done

}

case $1 in
    "all")
        benchmark_all_nn true true
        ;;
    "cpu")
        benchmark_all_nn true false
        ;;
    "hero")
        benchmark_all_nn false true
        ;;
    *)
        echo "Usage: $0 [all|cpu|hero]"
        exit 1
        ;;
esac
