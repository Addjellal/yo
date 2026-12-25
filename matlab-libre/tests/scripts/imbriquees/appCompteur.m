function app = appCompteur()
%APPCOMPTEUR Petite application : un bouton qui incrémente une étiquette.
    f = uifigure('Name', 'Compteur', 'Position', [100 100 300 160]);
    etiquette = uilabel(f, 'Text', '0', 'Position', [20 100 200 22]);
    bouton = uibutton(f, 'Text', 'Incrementer', 'Position', [20 40 140 28]);
    curseur = uislider(f, 'Limits', [0 10], 'Value', 1, 'Position', [180 40 100 3]);
    compteur = 0;
    bouton.ButtonPushedFcn = @(source, evenement) incrementer();
    app = struct('figure', f, 'etiquette', etiquette, 'bouton', bouton, ...
                 'curseur', curseur);
    function incrementer()
        compteur = compteur + curseur.Value;
        etiquette.Text = sprintf('%g', compteur);
    end
end
