function matlibre_sl_forme(bloc, x, y, largeur, hauteur, icone)
%MATLIBRE_SL_FORME Dessine un bloc, selon ce qu'il fait.
%   MATLIBRE_SL_FORME(BLOC,X,Y,L,H) trace le bloc centré en (X,Y).
%
%   La forme dit la fonction avant que le texte ne la nomme : un gain est
%   un triangle, une sommation un cercle, une source porte l'allure de
%   son signal. C'est la convention des schémas-blocs, et elle se lit
%   plus vite qu'une liste de rectangles étiquetés.
%
%   MATLIBRE_SL_FORME(BLOC,X,Y,L,H,ICONE) trace à la place l'icône d'un bloc
%   masqué, celle que rend MATLIBRE_SL_ICONE, quand elle dessine quelque
%   chose.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      figure;
%      matlibre_sl_forme(struct('type', 'gain', 'nom', 'k', ...
%                               'parametres', struct('Gain', 3)), 0, 0, 1.7, 1);
%
%   Voir aussi OPEN_SYSTEM, MATLIBRE_SL_FIL.
    remplissage = [1 1 1];
    contour = [0.15 0.15 0.15];
    if nargin > 5 && ~isempty(icone.elements)
        dessinerIcone(icone, [x - largeur/2, y - hauteur/2], [largeur hauteur], ...
                      remplissage, contour);
        nommer(bloc, x, y, hauteur);
        return
    end
    switch bloc.type
        case 'gain'
            % Un triangle pointant vers la droite, comme dans un schéma.
            patch([x - largeur/2, x - largeur/2, x + largeur/2], ...
                  [y - hauteur/2, y + hauteur/2, y], remplissage, ...
                  'EdgeColor', contour);
            texte(x - largeur/8, y, matlibre_sl_etiquette(bloc));
        case 'sum'
            % Un cercle, et les signes autour de lui.
            rectangle('Position', [x - hauteur/2, y - hauteur/2, hauteur, hauteur], ...
                      'Curvature', 1, 'FaceColor', remplissage, 'EdgeColor', contour);
            % Les signes vont dedans, près du bord d'où arrive chaque
            % entrée : posés dehors, la pointe de flèche les recouvrait.
            signes = matlibre_sl_signes(bloc);
            for k = 1:numel(signes)
                place = y + hauteur * (0.24 - 0.48 * (k - 1) / max(1, numel(signes) - 1));
                if numel(signes) == 1
                    place = y;
                end
                text(x - hauteur * 0.24, place, signes(k), ...
                     'HorizontalAlignment', 'center', 'FontSize', 10, 'Interpreter', 'none');
            end
        case {'inport', 'outport'}
            % Les bornes du modèle : un pentagone pointé vers le sens du
            % signal, comme dans Simulink. On voit d'un coup d'œil par où
            % le modèle est alimenté et par où il rend.
            demiL = largeur / 2;
            demiH = hauteur / 2;
            pointe = demiL * 0.45;
            if strcmp(bloc.type, 'inport')
                abscisses = [x - demiL, x + demiL - pointe, x + demiL, ...
                             x + demiL - pointe, x - demiL];
                ordonnees = [y - demiH, y - demiH, y, y + demiH, y + demiH];
            else
                abscisses = [x - demiL + pointe, x + demiL, x + demiL, ...
                             x - demiL + pointe, x - demiL];
                ordonnees = [y - demiH, y - demiH, y + demiH, y + demiH, y];
            end
            patch(abscisses, ordonnees, remplissage, 'EdgeColor', contour);
            texte(x, y, matlibre_sl_etiquette(bloc));
        case 'subsystem'
            % Un rectangle a double trait. Simulink distingue ainsi ce
            % qui s'ouvre de ce qui se calcule sur place : le second
            % trait dit qu'il y a un schema dessous.
            rectangle('Position', [x - largeur/2, y - hauteur/2, largeur, hauteur], ...
                      'FaceColor', remplissage, 'EdgeColor', contour);
            marge = min(largeur, hauteur) * 0.10;
            rectangle('Position', [x - largeur/2 + marge, y - hauteur/2 + marge, ...
                                   largeur - 2*marge, hauteur - 2*marge], ...
                      'EdgeColor', contour);
            texte(x, y, matlibre_sl_etiquette(bloc));
        otherwise
            rectangle('Position', [x - largeur/2, y - hauteur/2, largeur, hauteur], ...
                      'FaceColor', remplissage, 'EdgeColor', contour);
            allure = matlibre_sl_allure(bloc, x, y, largeur, hauteur);
            if ~allure
                texte(x, y, matlibre_sl_etiquette(bloc));
            end
    end
    nommer(bloc, x, y, hauteur);
end

% Le nom du bloc va dessous, hors du cadre : c'est là que Simulink le met,
% et cela laisse l'intérieur à ce que le bloc calcule. Il s'écrit tel quel,
% comme dans Simulink : un « Gain_1 » n'a pas d'indice.
function nommer(bloc, x, y, hauteur)
    text(x, y - hauteur * 0.85, bloc.nom, 'HorizontalAlignment', 'center', ...
         'FontSize', 9, 'Interpreter', 'none');
end

% Une icône de masque : ses points vont de 0 à 1 dans le cadre du bloc.
function dessinerIcone(icone, coin, taille, remplissage, contour)
    if icone.opaque
        patch(coin(1) + taille(1) * [0 1 1 0], coin(2) + taille(2) * [0 0 1 1], ...
              remplissage, 'EdgeColor', 'none');
    end
    for e = icone.elements
        px = coin(1) + taille(1) * e.x;
        py = coin(2) + taille(2) * e.y;
        switch e.genre
            case 'ligne'
                line(px, py, 'Color', e.couleur);
            case 'face'
                patch(px, py, e.couleur, 'EdgeColor', e.couleur);
            case 'image'
                [m, n, ~] = size(e.image);
                dx = diff(px) / n;
                dy = diff(py) / m;
                image('XData', [px(1) + dx/2, px(2) - dx/2], ...
                      'YData', [py(2) - dy/2, py(1) + dy/2], 'CData', e.image);
            otherwise
                text(px, py, e.texte, 'Color', e.couleur, 'FontSize', 10, ...
                     'HorizontalAlignment', e.horizontal, 'VerticalAlignment', ...
                     strrep(e.vertical, 'base', 'baseline'), 'Interpreter', e.interprete);
        end
    end
    if icone.cadre
        rectangle('Position', [coin taille], 'EdgeColor', contour);
    end
end

function texte(x, y, contenu)
    text(x, y, contenu, 'HorizontalAlignment', 'center', 'FontSize', 11, 'Interpreter', 'none');
end
