// models/LandRatePayment.js
import mongoose from 'mongoose';
const { Schema } = mongoose;

const LandRatePaymentSchema = new Schema({
  county:       { type: String, required: true },
  constituency: { type: String, required: true },
  ward:         { type: String, required: true },
  plotNumber:   { type: String, required: true },
  ownerName:    { type: String, required: true },
  areaHectares: { type: Number, required: true },
  feeAmount:    { type: Number, required: true },
  paymentRef:   { type: String },
  paidAt:       { type: Date },
  status:       { type: String, enum: ['pending','paid','failed'], default: 'pending' },
  createdBy:    { type: Schema.Types.ObjectId, ref: 'User', required: true },
}, { timestamps: true });

export default mongoose.models.LandRatePayment 
  || mongoose.model('LandRatePayment', LandRatePaymentSchema);
