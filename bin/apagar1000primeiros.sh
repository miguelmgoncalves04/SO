COUNT=0

while [ $COUNT -lt 1000 ]; do
    COUNT=$((COUNT + 1))

    echo $COUNT
    #sleep 0.0001
    /home/goncalo/Workspace/Projetos-2ºano/projetoSO/bin/dclient -d $COUNT 
    #sleep 0.0001
    # /home/goncalo/Workspace/Projetos-2ºano/projetoSO/bin/dclient -d $COUNT 
    #/home/goncalo/Workspace/Projetos-2ºano/projetoSO/bin/dclient -c $COUNT
done 

echo -e "\nConsultatos $COUNT documentos."