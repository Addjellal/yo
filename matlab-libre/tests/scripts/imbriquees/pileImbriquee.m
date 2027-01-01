function pileImbriquee(ou)
% Une erreur née dans une fonction imbriquée : de la fonction principale, ou
% d'une fonction locale.
    if strcmp(ou, 'principale')
        dedans()
    else
        locale()
    end
    function dedans()
        error('essai:imbriquee', 'panne');
    end
end

function locale()
    milieu()
    function milieu()
        fond()
        function fond()
            error('essai:imbriquee', 'panne');
        end
    end
end
