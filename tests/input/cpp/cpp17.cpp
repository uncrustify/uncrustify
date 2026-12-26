bool CompareGenomeByFeatureResults::clickOnLink(std::string const& inLink) {
   auto const[sequence, type, firstPosition, lastPosition] = parseLink(inLink);
   if (sequence.empty()) {
      return true;
   }
   return showFeature(statistics.nameDocumentA, type, firstPosition, lastPosition);
}

void make_arrays() {
   auto p = new char[12];
   auto q = new char const [12]();
   delete[] p;
   delete[] q;
}
