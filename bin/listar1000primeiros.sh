COUNT=0

while [ $COUNT -lt 1000 ]; do
    COUNT=$((COUNT + 1))

    echo $COUNT
    # sleep 0.0001
    /home/goncalo/Workspace/Projetos-2ºano/projetoSO/bin/dclient -l $COUNT "a"
    # sleep 0.0001
    /home/goncalo/Workspace/Projetos-2ºano/projetoSO/bin/dclient -l $COUNT "a"
    #/home/goncalo/Workspace/Projetos-2ºano/projetoSO/bin/dclient -c $COUNT
done 

echo -e "\nConsultatos $COUNT documentos."