function f = fabriqueEssai()
% Une poignee vers une fonction imbriquee, appelee d'un autre fichier.
    f = @dedans;
    function v = dedans()
        v = mfilename;
    end
end
