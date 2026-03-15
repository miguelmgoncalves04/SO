ITS=1000
ITERATIONS_OPTIMAL_CACHE_SIZE=10
CACHE_SIZES="0 8 16 32 64 128 256 512"
SERVER_BIN_DIR=/home/goncalo/Workspace/Projetos-2ºano/projetoSO/bin/
FILES_DIR=/home/goncalo/Workspace/Projetos-2ºano/projetoSO/cenasParaIndexar/DatasetTest/Gdataset/
TMP_DIR=/home/goncalo/Workspace/Projetos-2ºano/projetoSO/tmp/

MAX_KEY_LOOKUP=1500
MIN_KEY_LOOKUP=1400

function run {

    rm -f $TMP_DIR/fifoPartilhado

    CACHE_SIZE=$1
    #echo "-- RUN with cache size $CACHE_SIZE"
    echo -n "-- TOTAL CACHE SIZED $CACHE_SIZE: "

    cd $SERVER_BIN_DIR
    # start server with cache
    ./dserver $FILES_DIR $CACHE_SIZE 2>&1 > $TMP_DIR/dserver.cache-$CACHE_SIZE.log &
    sleep 1

    begin_total_ts=`date +%s%N`   
    for iteration in $(seq 1 $ITS); do
#        echo "================= ITERATION: $iteration"
        begin_ts=`date +%s%N`
        key=$(($RANDOM%($MAX_KEY_LOOKUP-$MIN_KEY_LOOKUP+1)+$MIN_KEY_LOOKUP))
        /home/goncalo/Workspace/Projetos-2ºano/projetoSO/bin/dclient -l $key "a" 2>&1 >> $TMP_DIR/dclient.cache-$CACHE_SIZE.log
        end_ts=`date +%s%N`
        #echo "-- ITERATION #$iteration : elapsed: $(($end_ts - $begin_ts)) nanoseconds"
    done 
    end_total_ts=`date +%s%N`

    echo "$(($end_total_ts - $begin_total_ts)) nanoseconds"

    /home/goncalo/Workspace/Projetos-2ºano/projetoSO/bin/dclient -f 
}

# for it in $(seq 1 $ITERATIONS_OPTIMAL_CACHE_SIZE); do
#     run 0
# done

# for it in $(seq 1 $ITERATIONS_OPTIMAL_CACHE_SIZE); do
#     run 256
# done


for cs in $CACHE_SIZES; do
    run $cs
done




