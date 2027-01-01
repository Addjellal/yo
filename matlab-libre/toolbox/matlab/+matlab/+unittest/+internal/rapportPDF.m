function rapportPDF(resultats, groupes, diagnostics, o)
%RAPPORTPDF Écrit un rapport de tests en PDF (interne).
%   matlab.unittest.internal.rapportPDF(RESULTATS, GROUPES, DIAGNOSTICS, O)
%   écrit le rapport d'un tableau de TestResult ; GROUPES et DIAGNOSTICS
%   sont ceux de CONTENURAPPORT. O est une structure : Destination, le
%   fichier « .pdf », vide pour un fichier temporaire ; PageOrientation,
%   'portrait' ou 'landscape' ; Title ; Commandes, le texte de la fenêtre
%   de commande.
%
%   Exemple :
%      nargin('matlab.unittest.internal.rapportPDF')    % 4
%
%   Voir aussi MATLAB.UNITTEST.INTERNAL.DOCUMENTPDF, MATLAB.UNITTEST.INTERNAL.RAPPORTDOCX.
    fichier = matlab.unittest.internal.fichierRapport(o.Destination, '.pdf');
    fprintf('Generating test report. Please wait.\n');
    fprintf('    Preparing content for the test report.\n');
    c = matlab.unittest.internal.contenuRapport(resultats, groupes, diagnostics, o);
    fprintf('    Adding content to the test report.\n');
    p = nouvellePage(miseEnPage(o.PageOrientation));
    p = entete(p, c);
    p = sommaire(p, c);
    for g = 1:numel(c.Groupes)
        p = titreGroupe(p, c.Groupes(g).Nom, sprintf('file%d', g));
        for t = 1:numel(c.Groupes(g).Tests)
            p = unTest(p, c.Groupes(g).Tests(t));
        end
    end
    if ~isempty(c.Commandes)
        p = titreGroupe(p, 'Command Window Output', 'commands');
        p = bloc(p, c.Commandes);
    end
    piedsDePage(p, c);
    fprintf('    Writing test report to file.\n');
    enregistrer(p.Document, fichier, c.Titre)
    fprintf('Test report has been saved to:\n %s\n', fichier);
end

function p = miseEnPage(orientation)
% Du A4, 50 points de marge. Les couleurs sont celles du rapport HTML.
    cotes = [595.28, 841.89];
    if strcmp(orientation, 'landscape')
        cotes = fliplr(cotes);
    end
    p.Document = matlab.unittest.internal.DocumentPDF(cotes(1), cotes(2));
    p.Gauche = 50;
    p.Droite = cotes(1) - 50;
    p.Haut = 50;
    p.Bas = cotes(2) - 60;
    p.Y = 0;
    p.Encre = [28 35 48] / 255;
    p.Doux = [91 101 117] / 255;
    p.Trait = [213 218 226] / 255;
    p.Fond = [244 246 249] / 255;
    p.Couleurs = {[31 122 67] / 255, [179 38 30] / 255, [138 90 0] / 255, p.Doux};
end

function p = nouvellePage(p)
    ajouterPage(p.Document)
    p.Y = p.Haut;
end

function p = reserver(p, hauteur)
% Une page neuve s'il ne reste pas HAUTEUR points.
    if p.Y + hauteur > p.Bas
        p = nouvellePage(p);
    end
end

function p = entete(p, c)
    d = p.Document;
    for ligne = couper(d, c.Titre, 2, 20, p.Droite - p.Gauche)
        ecrire(d, p.Gauche, p.Y + 18, ligne{1}, 2, 20, p.Encre)
        p.Y = p.Y + 25;
    end
    points = char(183);
    dit = sprintf('%s %s %s %s %s %s %s', c.Date, points, c.Nombre, points, c.Duree, points, ...
                  c.Machine);
    for ligne = couper(d, dit, 1, 9, p.Droite - p.Gauche)
        ecrire(d, p.Gauche, p.Y + 9, ligne{1}, 1, 9, p.Doux)
        p.Y = p.Y + 13;
    end
    p.Y = p.Y + 14;
    x = p.Gauche;
    for k = 1:4
        nombre = sprintf('%d', c.Comptes(k));
        ecrire(d, x, p.Y + 16, nombre, 2, 18, p.Couleurs{k})
        x = x + mesurer(d, nombre, 2, 18) + 5;
        ecrire(d, x, p.Y + 16, c.Etats{k}, 1, 10, p.Couleurs{k})
        x = x + mesurer(d, c.Etats{k}, 1, 10) + 28;
    end
    p.Y = p.Y + 36;
end

function p = sommaire(p, c)
% Une ligne par classe ou par fichier, qui mène à ses tests.
    d = p.Document;
    colonnes = p.Droite - [240 196 132 82 0];
    place = colonnes(1) - 45 - p.Gauche;
    p = titresSommaire(p, colonnes);
    for g = 1:numel(c.Groupes)
        lignes = couper(d, c.Groupes(g).Nom, 1, 10, place);
        if p.Y + 13 * numel(lignes) + 8 > p.Bas
            p = nouvellePage(p);
            p = titresSommaire(p, colonnes);
        end
        lier(d, p.Gauche, p.Y, place, 13 * numel(lignes) + 6, sprintf('file%d', g))
        valeurs = [arrayfun(@(n) sprintf('%d', n), c.Groupes(g).Comptes, ...
                            'UniformOutput', false), {sprintf('%.5g', c.Groupes(g).Duree)}];
        for k = 1:5
            aDroite(d, colonnes(k), p.Y + 14, valeurs{k}, 1, 10, p.Encre)
        end
        for ligne = lignes
            ecrire(d, p.Gauche, p.Y + 14, ligne{1}, 1, 10, p.Encre)
            p.Y = p.Y + 13;
        end
        p.Y = p.Y + 7;
        trait(d, p.Gauche, p.Droite, p.Y, p.Trait)
    end
    p.Y = p.Y + 10;
end

function p = titresSommaire(p, colonnes)
    d = p.Document;
    ecrire(d, p.Gauche, p.Y + 10, 'Test file', 2, 9, p.Encre)
    titres = {'Passed', 'Failed', 'Incomplete', 'Not run', 'Duration (s)'};
    for k = 1:5
        aDroite(d, colonnes(k), p.Y + 10, titres{k}, 2, 9, p.Encre)
    end
    p.Y = p.Y + 16;
    trait(d, p.Gauche, p.Droite, p.Y, p.Trait)
end

function aDroite(d, x, y, texte, police, taille, couleur)
    ecrire(d, x - mesurer(d, texte, police, taille), y, texte, police, taille, couleur)
end

function p = titreGroupe(p, nom, ancre)
    d = p.Document;
    lignes = couper(d, nom, 2, 14, p.Droite - p.Gauche);
    % Le titre ne reste pas seul au bas d'une page.
    p = reserver(p, 20 + 18 * numel(lignes) + 45);
    if p.Y > p.Haut
        p.Y = p.Y + 20;
    end
    ancrer(d, ancre, p.Y - 6)
    signaler(d, nom, p.Y - 6)
    for ligne = lignes
        ecrire(d, p.Gauche, p.Y + 13, ligne{1}, 2, 14, p.Encre)
        p.Y = p.Y + 18;
    end
    p.Y = p.Y + 4;
end

function p = unTest(p, t)
    d = p.Document;
    couleur = p.Couleurs{strcmp({'Passed', 'Failed', 'Incomplete', 'Not run'}, t.Etat)};
    duree = sprintf('%.5g s', t.Duree);
    x = p.Gauche + 62;
    lignes = couper(d, t.Nom, 1, 10, p.Droite - x - mesurer(d, duree, 1, 9) - 12);
    hauteur = 13 * numel(lignes) + 8;
    if ~isempty(t.Diagnostics)
        hauteur = hauteur + 40;
    end
    p = reserver(p, hauteur);
    trait(d, p.Gauche, p.Droite, p.Y, p.Trait)
    ecrire(d, p.Gauche, p.Y + 14, t.Etat, 2, 10, couleur)
    aDroite(d, p.Droite, p.Y + 14, duree, 1, 9, p.Doux)
    for ligne = lignes
        ecrire(d, x, p.Y + 14, ligne{1}, 1, 10, p.Encre)
        p.Y = p.Y + 13;
    end
    p.Y = p.Y + 8;
    for k = 1:numel(t.Diagnostics)
        p = bloc(p, t.Diagnostics{k});
        p.Y = p.Y + 8;
    end
end

function p = bloc(p, texte)
% Un texte à chasse fixe sur un fond, qui peut passer d'une page à l'autre.
    d = p.Document;
    lignes = matlab.unittest.internal.lignesBloc(texte);
    coupees = cell(1, numel(lignes));
    for k = 1:numel(lignes)
        coupees{k} = couper(d, lignes{k}, 3, 8, p.Droite - p.Gauche - 16);
    end
    coupees = [coupees{:}];
    k = 1;
    while k <= numel(coupees)
        p = reserver(p, 12 + 11);
        n = min(numel(coupees) - k + 1, floor((p.Bas - p.Y - 12) / 11));
        rectangle(d, p.Gauche, p.Y, p.Droite - p.Gauche, 12 + 11 * n, p.Fond)
        for ligne = coupees(k:k + n - 1)
            ecrire(d, p.Gauche + 8, p.Y + 14, ligne{1}, 3, 8, p.Encre)
            p.Y = p.Y + 11;
        end
        p.Y = p.Y + 12;
        k = k + n;
    end
end

function piedsDePage(p, c)
    d = p.Document;
    n = nombre(d);
    for k = 1:n
        reprendrePage(d, k)
        dit = sprintf('Page %d of %d', k, n);
        place = p.Droite - p.Gauche - mesurer(d, dit, 1, 8) - 20;
        titre = couper(d, c.Titre, 1, 8, place);
        ecrire(d, p.Gauche, p.Bas + 26, titre{1}, 1, 8, p.Doux)
        aDroite(d, p.Droite, p.Bas + 26, dit, 1, 8, p.Doux)
    end
end
