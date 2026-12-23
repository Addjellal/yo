function varargout = ImbriqueesEssai(cas)
% Des objets dans la portée de fonctions imbriquées, pour test_destructeurs.
o = DestructeurEssai(cas);
appel = [];
switch cas
    case 'gardee'          % la poignée reste ici : rien ne la tient dehors
        appel = @lire;
        rangee = {struct('f', @() lire())}; %#ok<NASGU>
    case 'rendue'
        varargout{1} = @lire;
    case 'relais'          % rendue à travers une cellule et une fonction anonyme
        appel = @lire;
        varargout{1} = {@() appel()};
    case 'objet'           % dans un objet local, qui tient la portée lui aussi
        autre = DestructeurEssai('second');
        autre.Contenu = @lire;
    case 'donnee'          % dans un objet que l'appelant tient
        varargout{1} = DestructeurEssai('dehors');
        varargout{1}.Contenu = @lire;
end
if ~isempty(appel)
    assert(strcmp(appel(), cas));
end
    function n = lire()
        n = o.Nom;
    end
end
